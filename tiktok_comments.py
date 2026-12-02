#!/usr/bin/env python3
"""Extract all comments from a TikTok video into a text file.

Usage:
    python3 tiktok_comments.py <tiktok-video-url> [--no-replies]

Output file is named after the URL, e.g.
    https://www.tiktok.com/@60_secondscience/video/7202658854109269290
    -> 60_secondscience_7202658854109269290.txt

Each line is tab-separated:
    <sequence number>\t<numeric user id>\t<@handle>\t<comment text>

If TikTok refuses anonymous requests, copy the Cookie header from a logged-in
browser session into the environment variable TIKTOK_COOKIE and re-run.
"""

import json
import os
import re
import sys
import time
import urllib.parse
import urllib.request

API = "https://www.tiktok.com/api/comment/list/"
REPLY_API = "https://www.tiktok.com/api/comment/list/reply/"
PAGE_SIZE = 50
DELAY = 0.5  # seconds between requests, to be polite and avoid rate limits

HEADERS = {
    "User-Agent": ("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
                   "(KHTML, like Gecko) Chrome/124.0 Safari/537.36"),
    "Referer": "https://www.tiktok.com/",
    "Accept": "application/json, text/plain, */*",
}


def parse_url(url):
    """Return (account, video_id) from a TikTok video URL."""
    m = re.search(r"tiktok\.com/@([^/?#]+)/video/(\d+)", url)
    if m:
        return m.group(1), m.group(2)
    m = re.search(r"(\d{15,})", url)
    if m:
        return "video", m.group(1)
    sys.exit(f"Could not find a video ID in URL: {url}")


def get_json(url, params):
    full = url + "?" + urllib.parse.urlencode(params)
    headers = dict(HEADERS)
    cookie = os.environ.get("TIKTOK_COOKIE")
    if cookie:
        headers["Cookie"] = cookie
    for attempt in range(4):
        try:
            req = urllib.request.Request(full, headers=headers)
            with urllib.request.urlopen(req, timeout=30) as resp:
                body = resp.read().decode("utf-8", "replace")
            if not body.strip():
                raise ValueError("empty response (TikTok may require TIKTOK_COOKIE)")
            return json.loads(body)
        except Exception as e:  # network error, bad JSON, etc.
            if attempt == 3:
                raise
            print(f"  retrying after error: {e}", file=sys.stderr)
            time.sleep(2 ** attempt)


def clean(text):
    """Keep each comment on a single line."""
    return re.sub(r"\s+", " ", text or "").strip()


def user_of(c):
    """Return (numeric user id, @handle)."""
    u = c.get("user") or {}
    return u.get("uid") or "unknown", u.get("unique_id") or "unknown"


def fetch_replies(video_id, comment_id):
    cursor = 0
    while True:
        data = get_json(REPLY_API, {
            "aid": 1988, "item_id": video_id, "comment_id": comment_id,
            "count": PAGE_SIZE, "cursor": cursor,
        })
        for r in data.get("comments") or []:
            yield r
        if not data.get("has_more"):
            break
        cursor = data.get("cursor", cursor + PAGE_SIZE)
        time.sleep(DELAY)


def fetch_comments(video_id, include_replies=True):
    cursor = 0
    while True:
        data = get_json(API, {
            "aid": 1988, "aweme_id": video_id,
            "count": PAGE_SIZE, "cursor": cursor,
        })
        if data.get("status_code") not in (0, None):
            sys.exit(f"TikTok returned an error: {data.get('status_msg') or data}")
        for c in data.get("comments") or []:
            yield c
            if include_replies and c.get("reply_comment_total", 0) > 0:
                yield from fetch_replies(video_id, c["cid"])
        if not data.get("has_more"):
            break
        cursor = data.get("cursor", cursor + PAGE_SIZE)
        time.sleep(DELAY)


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    if len(args) != 1:
        sys.exit(__doc__)
    include_replies = "--no-replies" not in sys.argv

    url = args[0]
    account, video_id = parse_url(url)
    out_name = f"{account}_{video_id}.txt"

    count = 0
    seen = set()
    with open(out_name, "w", encoding="utf-8") as f:
        for c in fetch_comments(video_id, include_replies):
            cid = c.get("cid")
            if cid in seen:
                continue
            seen.add(cid)
            count += 1
            uid, handle = user_of(c)
            f.write(f"{count}\t{uid}\t{handle}\t{clean(c.get('text'))}\n")
            if count % 100 == 0:
                print(f"  {count} comments...", file=sys.stderr)

    print(f"Wrote {count} comments to {out_name}")


if __name__ == "__main__":
    main()
