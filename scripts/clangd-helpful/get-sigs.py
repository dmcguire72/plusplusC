
#!/usr/bin/env python3

import sys
from pathlib import Path
from clang import cindex


def extract_signatures(filename, clang_args=None):
    filename = str(Path(filename).resolve())
    source = Path(filename).read_text()
    lines = source.splitlines()

    index = cindex.Index.create()

    args = ["-x", "c", "-std=gnu11"] + (clang_args or [])

    tu = index.parse(filename, args=args)

    target_file = Path(filename).resolve()
    functions = []

    for cursor in tu.cursor.get_children():
        if cursor.kind != cindex.CursorKind.FUNCTION_DECL:
            continue

        if not cursor.is_definition():
            continue

        if cursor.location.file is None:
            continue

        if Path(cursor.location.file.name).resolve() != target_file:
            continue

        body = next(
            (
                child for child in cursor.get_children()
                if child.kind == cindex.CursorKind.COMPOUND_STMT
            ),
            None
        )

        if body is None:
            continue

        start_line = cursor.extent.start.line
        brace_line = body.extent.start.line
        brace_column = body.extent.start.column

        brace_prefix = lines[brace_line - 1][:brace_column - 1]

        if not brace_prefix.strip():
            end_line = brace_line - 1
        else:
            end_line = brace_line

        functions.append((
            cursor.spelling,
            start_line,
            end_line
        ))

    for name, start, end in sorted(functions, key=lambda x: x[1]):
        for line_number in range(start, end + 1):
            print(lines[line_number - 1])



if __name__ == "__main__":
    if len(sys.argv) < 2:
        print(f"Usage: {sys.argv[0]} file.c [clang arguments...]")
        sys.exit(1)

    extract_signatures(sys.argv[1], sys.argv[2:])
