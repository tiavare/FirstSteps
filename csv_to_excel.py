#!/usr/bin/env python3
"""Convert the empathy-scoring CSV files to formatted Excel workbooks.

Usage:
    python3 csv_to_excel.py [scores_dir]      (default: scores)

For each of these files in scores_dir, writes an .xlsx beside it:
    author_summary.csv  -> author_summary.xlsx
    video_scores.csv    -> video_scores.xlsx  (a sheet per author + "All videos")
    comment_scores.csv  -> comment_scores.xlsx

Requires: pip install openpyxl
"""

import csv
import os
import sys

from openpyxl import Workbook
from openpyxl.styles import Alignment, Font, PatternFill
from openpyxl.utils import get_column_letter

FONT = Font(name="Arial", size=10)
HEADER_FONT = Font(name="Arial", size=10, bold=True)
LINK_FONT = Font(name="Arial", size=10, color="0563C1", underline="single")
HEADER_FILL = PatternFill("solid", fgColor="D9E1F2")

# Text columns that look numeric but must stay text (IDs longer than Excel's
# 15-digit precision would otherwise be rounded).
TEXT_COLUMNS = {"video_id", "user_id", "handle", "account", "author", "url", "comment"}
SCORE_NOTE = ("Scores are 0-100: the mean of Claude's 0-3 ratings for the "
              "comments, divided by 3, times 100. Blank = no comments of that kind.")


def nice(header):
    return header.replace("_", " ").capitalize()


def convert(value, column):
    if column in TEXT_COLUMNS or value == "":
        return value
    try:
        return float(value) if "." in value else int(value)
    except ValueError:
        try:
            return float(value)
        except ValueError:
            return value


def add_sheet(wb, title, header, rows, note=None):
    ws = wb.create_sheet(title[:31])
    ws.append([nice(h) for h in header])
    for cell in ws[1]:
        cell.font = HEADER_FONT
        cell.fill = HEADER_FILL
        cell.alignment = Alignment(wrap_text=True, vertical="top")
    for row in rows:
        ws.append([convert(row.get(h, ""), h) for h in header])

    widths = {}
    for r, row in enumerate(ws.iter_rows(min_row=2), start=2):
        for cell, h in zip(row, header):
            cell.font = FONT
            if h == "url" and cell.value:
                cell.hyperlink = cell.value
                cell.font = LINK_FONT
            elif isinstance(cell.value, float):
                cell.number_format = "0.0"
            if h == "comment":
                cell.alignment = Alignment(wrap_text=True, vertical="top")
    for i, h in enumerate(header, start=1):
        longest = max([len(nice(h)) // 2 + 2] +
                      [len(str(c.value)) for c in ws[get_column_letter(i)][1:200]
                       if c.value is not None])
        widths[i] = 70 if h == "comment" else min(max(longest + 2, 8), 45)
        ws.column_dimensions[get_column_letter(i)].width = widths[i]

    ws.freeze_panes = "A2"
    if rows:
        ws.auto_filter.ref = ws.dimensions
    if note:
        r = ws.max_row + 2
        ws.cell(row=r, column=1, value=note).font = Font(name="Arial", size=9, italic=True)
    return ws


def read_csv(path):
    with open(path, encoding="utf-8", newline="") as f:
        reader = csv.DictReader(f)
        return reader.fieldnames, list(reader)


def main():
    scores_dir = sys.argv[1] if len(sys.argv) > 1 else "scores"
    made = []

    path = os.path.join(scores_dir, "author_summary.csv")
    if os.path.exists(path):
        header, rows = read_csv(path)
        wb = Workbook()
        wb.remove(wb.active)
        add_sheet(wb, "Author summary", header, rows,
                  SCORE_NOTE + " 'Video mean' weights each video equally; "
                  "'comment mean' weights each comment equally. 'Author' columns "
                  "score the creator's own replies.")
        out = path[:-4] + ".xlsx"
        wb.save(out)
        made.append(out)

    path = os.path.join(scores_dir, "video_scores.csv")
    if os.path.exists(path):
        header, rows = read_csv(path)
        wb = Workbook()
        wb.remove(wb.active)
        for author in sorted({r["author"] for r in rows}):
            add_sheet(wb, author, header, [r for r in rows if r["author"] == author],
                      SCORE_NOTE)
        add_sheet(wb, "All videos", header, rows, SCORE_NOTE)
        out = path[:-4] + ".xlsx"
        wb.save(out)
        made.append(out)

    path = os.path.join(scores_dir, "comment_scores.csv")
    if os.path.exists(path):
        header, rows = read_csv(path)
        rows.sort(key=lambda r: (r["account"], r["video_id"], int(r["n"])))
        wb = Workbook()
        wb.remove(wb.active)
        add_sheet(wb, "Comments", header, rows,
                  "Ratings: 0 = absent, 1 = slight, 2 = clear, 3 = strong. "
                  "Is author = 1 marks the creator's own replies.")
        out = path[:-4] + ".xlsx"
        wb.save(out)
        made.append(out)

    if not made:
        sys.exit(f"No score CSV files found in {scores_dir}/ - run score_empathy.py first.")
    for m in made:
        print(f"Wrote {m}")


if __name__ == "__main__":
    main()
