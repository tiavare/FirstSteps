#!/usr/bin/env python3
"""Score TikTok comments for five empathy dimensions using Claude, then
build a per-video table for each author.

Usage:
    python3 score_empathy.py [comments_dir] [output_dir]

Defaults: comments_dir = comments, output_dir = scores

Input: files named <account>_<videoid>.txt with tab-separated lines
    <n>\t<numeric user id>\t<@handle>\t<comment>
(as produced by tiktok_comments.py).

Each comment is rated 0-3 on:
    affective empathy, cognitive empathy, compassionate empathy,
    emotional intelligence, audience connection
(0 = absent, 1 = slight, 2 = clear, 3 = strong).

Comments posted by the video's own author are scored separately from
audience comments.

Outputs (in output_dir):
    comment_scores.csv  every comment with its five ratings (also a cache:
                        videos already scored are skipped on re-runs)
    video_scores.csv    one row per video; each dimension is the mean
                        rating rescaled to 0-100, for audience comments and
                        for the author's own replies
    author_summary.csv  per-author averages across their videos
    *.xlsx              Excel copies of the three files (via csv_to_excel.py)

Needs an Anthropic API key in ANTHROPIC_API_KEY (or an `ant auth login`
profile). Requires: pip install anthropic pydantic openpyxl
"""

import csv
import os
import sys
from concurrent.futures import ThreadPoolExecutor, as_completed

import anthropic
from pydantic import BaseModel

MODEL = "claude-opus-5-5"
CHUNK = 60        # comments per API request
WORKERS = 4       # parallel API requests

# Account handle -> author name used in the tables.
AUTHORS = {
    "60_secondscience": "Julia Bauman",
    "kyrabellejohnson": "Kyra Belle Johnson",
}

DIMENSIONS = [
    "affective_empathy",
    "cognitive_empathy",
    "compassionate_empathy",
    "emotional_intelligence",
    "audience_connection",
]

SYSTEM = """You are a research assistant coding TikTok comments for a study of empathy in social-media comment sections. Rate each comment independently on five dimensions using this scale:

0 = absent, 1 = slight, 2 = clear, 3 = strong

Dimensions:

affective_empathy - The writer shares, mirrors or resonates with someone else's feelings (feeling WITH another). Examples: "this made me tear up", "I feel your frustration", "so happy for you!".

cognitive_empathy - The writer shows understanding of another person's perspective, thoughts or situation (perspective-taking), whether or not they share the feeling. Examples: "I can see why people worry about this", "that must be hard while finishing a PhD", acknowledging another commenter's point before replying.

compassionate_empathy - Concern for someone's wellbeing combined with an urge to help or support: encouragement, offers of help, advice given kindly, well-wishes. Examples: "hang in there, it gets better", "sending love", "happy to share resources if useful".

emotional_intelligence - Awareness and skilful handling of emotions in the exchange: tact, respectful disagreement, de-escalation, naming emotions appropriately, self-awareness, humour that eases tension. Hostile, mocking, dismissive or inflammatory comments score 0. Neutral factual statements score 0 or 1.

audience_connection - The degree of personal connection or relationship between the writer and the creator or community: addressing the creator personally, gratitude, loyalty ("I love your content"), sharing a personal story, questions that invite dialogue, constructive engagement with other commenters. For comments written BY THE CREATOR, rate how much they connect with and engage their audience.

Guidance:
- Comments are listed in thread order: replies follow the comment they answer, so use neighbouring lines as context.
- Lines marked [CREATOR] were written by the video's creator; rate them on the same scale.
- Emoji-only or very short comments: rate only the emotion that is clearly expressed (usually 0-1).
- Sarcasm: rate the intended meaning, not the literal words.
- Spam or off-topic comments score 0 on everything.
- Return exactly one rating object per numbered comment, using its number."""


class CommentRating(BaseModel):
    n: int
    affective_empathy: int
    cognitive_empathy: int
    compassionate_empathy: int
    emotional_intelligence: int
    audience_connection: int


class Ratings(BaseModel):
    ratings: list[CommentRating]


def read_comments(path):
    rows = []
    with open(path, encoding="utf-8") as f:
        for line in f:
            parts = line.rstrip("\n").split("\t", 3)
            if len(parts) == 4:
                rows.append({"n": int(parts[0]), "uid": parts[1],
                             "handle": parts[2], "text": parts[3]})
    return rows


def rate_chunk(client, account, chunk):
    lines = []
    for c in chunk:
        tag = " [CREATOR]" if c["handle"] == account else ""
        lines.append(f'{c["n"]}. @{c["handle"]}{tag}: {c["text"]}')
    prompt = ("Rate each of these comments from one TikTok video.\n\n"
              + "\n".join(lines))
    resp = client.beta.messages.parse(
        model=MODEL,
        max_tokens=16000,
        betas=["server-side-fallback-2026-07-01"],
        fallbacks="default",
        output_config={"effort": "medium"},
        system=SYSTEM,
        messages=[{"role": "user", "content": prompt}],
        output_format=Ratings,
    )
    if resp.stop_reason == "refusal" or resp.parsed_output is None:
        raise RuntimeError(f"no ratings returned (stop_reason={resp.stop_reason})")
    got = {r.n: r for r in resp.parsed_output.ratings}
    missing = [c["n"] for c in chunk if c["n"] not in got]
    if missing:
        raise RuntimeError(f"ratings missing for comments {missing}")
    return got


def score_file(client, path):
    """Return a list of per-comment score rows for one comment file."""
    name = os.path.basename(path)[:-4]
    account, video_id = name.rsplit("_", 1)
    comments = read_comments(path)
    rows = []
    for i in range(0, len(comments), CHUNK):
        chunk = comments[i:i + CHUNK]
        for attempt in range(3):
            try:
                got = rate_chunk(client, account, chunk)
                break
            except (RuntimeError, anthropic.APIError) as e:
                if attempt == 2:
                    raise
                print(f"  {name}: retrying chunk ({e})", file=sys.stderr)
        for c in chunk:
            r = got[c["n"]]
            row = {"account": account, "video_id": video_id, "n": c["n"],
                   "user_id": c["uid"], "handle": c["handle"],
                   "is_author": int(c["handle"] == account), "comment": c["text"]}
            for d in DIMENSIONS:
                row[d] = max(0, min(3, getattr(r, d)))
            rows.append(row)
    return name, rows


COMMENT_FIELDS = ["account", "video_id", "n", "user_id", "handle", "is_author",
                  "comment"] + DIMENSIONS


def load_cache(path):
    done = {}
    if os.path.exists(path):
        with open(path, encoding="utf-8", newline="") as f:
            for row in csv.DictReader(f):
                done.setdefault(f'{row["account"]}_{row["video_id"]}', []).append(row)
    return done


def mean_0_100(rows, dim):
    if not rows:
        return ""
    return round(sum(int(r[dim]) for r in rows) / len(rows) / 3 * 100, 1)


def main():
    comments_dir = sys.argv[1] if len(sys.argv) > 1 else "comments"
    out_dir = sys.argv[2] if len(sys.argv) > 2 else "scores"
    os.makedirs(out_dir, exist_ok=True)
    cache_path = os.path.join(out_dir, "comment_scores.csv")

    files = sorted(f for f in os.listdir(comments_dir)
                   if f.endswith(".txt") and "_" in f and f != "urls.txt")
    scored = load_cache(cache_path)
    todo = [f for f in files if f[:-4] not in scored]
    print(f"{len(files)} comment files; {len(files) - len(todo)} already scored; "
          f"{len(todo)} to score")

    if todo:
        client = anthropic.Anthropic()
        new_file = not os.path.exists(cache_path)
        with open(cache_path, "a", encoding="utf-8", newline="") as out, \
                ThreadPoolExecutor(WORKERS) as pool:
            writer = csv.DictWriter(out, fieldnames=COMMENT_FIELDS)
            if new_file:
                writer.writeheader()
            futures = {pool.submit(score_file, client, os.path.join(comments_dir, f)): f
                       for f in todo}
            for k, fut in enumerate(as_completed(futures), 1):
                f = futures[fut]
                try:
                    name, rows = fut.result()
                except Exception as e:
                    print(f"  [{k}/{len(todo)}] FAILED {f}: {e}", file=sys.stderr)
                    continue
                writer.writerows(rows)
                out.flush()
                scored[name] = [{k2: str(v) for k2, v in r.items()} for r in rows]
                print(f"  [{k}/{len(todo)}] {f}: {len(rows)} comments")

    # Per-video table.
    video_rows = []
    for f in files:
        name = f[:-4]
        account, video_id = name.rsplit("_", 1)
        rows = scored.get(name, [])
        audience = [r for r in rows if r["is_author"] == "0"]
        author = [r for r in rows if r["is_author"] == "1"]
        v = {"author": AUTHORS.get(account, account), "account": account,
             "video_id": video_id,
             "url": f"https://www.tiktok.com/@{account}/video/{video_id}",
             "scored": int(name in scored),
             "audience_comments": len(audience), "author_replies": len(author)}
        for d in DIMENSIONS:
            v[d] = mean_0_100(audience, d)
        for d in DIMENSIONS:
            v["author_" + d] = mean_0_100(author, d)
        video_rows.append(v)
    video_rows.sort(key=lambda v: (v["author"], v["video_id"]))

    video_path = os.path.join(out_dir, "video_scores.csv")
    with open(video_path, "w", encoding="utf-8", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(video_rows[0].keys()))
        w.writeheader()
        w.writerows(video_rows)

    # Per-author summary: mean of video scores (each video weighted equally)
    # and comment-weighted mean (each comment weighted equally).
    summary = []
    for author in sorted({v["author"] for v in video_rows}):
        vids = [v for v in video_rows if v["author"] == author]
        all_rows = [r for v in vids for r in scored.get(f'{v["account"]}_{v["video_id"]}', [])]
        audience = [r for r in all_rows if r["is_author"] == "0"]
        creator = [r for r in all_rows if r["is_author"] == "1"]
        s = {"author": author, "videos": len(vids),
             "videos_with_comments": sum(1 for v in vids if v["audience_comments"]),
             "audience_comments": len(audience), "author_replies": len(creator)}
        for d in DIMENSIONS:
            vals = [v[d] for v in vids if v[d] != ""]
            s[d + "_video_mean"] = round(sum(vals) / len(vals), 1) if vals else ""
            s[d + "_comment_mean"] = mean_0_100(audience, d)
        for d in DIMENSIONS:
            s["author_" + d] = mean_0_100(creator, d)
        summary.append(s)

    summary_path = os.path.join(out_dir, "author_summary.csv")
    with open(summary_path, "w", encoding="utf-8", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(summary[0].keys()))
        w.writeheader()
        w.writerows(summary)

    print(f"Wrote {video_path}, {summary_path} and {cache_path}")

    # Excel copies of the three CSV files.
    import subprocess
    subprocess.run([sys.executable, os.path.join(os.path.dirname(os.path.abspath(__file__)),
                                                 "csv_to_excel.py"), out_dir])


if __name__ == "__main__":
    main()
