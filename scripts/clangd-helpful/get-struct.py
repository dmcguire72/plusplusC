
#!/usr/bin/env python3

import sys
from pathlib import Path
from clang import cindex

def find_struct(tu, struct_name, target_file):
    struct_name = struct_name.removeprefix("struct ").strip()
    target_file = Path(target_file).resolve()

    typedefs = []
    structs = []

    for cursor in tu.cursor.get_children():
        if cursor.kind == cindex.CursorKind.TYPEDEF_DECL:
            if cursor.spelling != struct_name:
                continue

            underlying = cursor.underlying_typedef_type.get_declaration()

            if (
                underlying.kind == cindex.CursorKind.STRUCT_DECL
                and underlying.is_definition()
            ):
                typedefs.append(cursor)

        elif cursor.kind == cindex.CursorKind.STRUCT_DECL:
            if cursor.spelling == struct_name and cursor.is_definition():
                structs.append(cursor)

    for cursor in typedefs + structs:
        if cursor.location.file is None:
            continue

        if Path(cursor.location.file.name).resolve() == target_file:
            return cursor

    return None


def find_declaration_end(source, offset):
    i = offset

    while i < len(source):
        if source[i:i + 1] in (b" ", b"\t", b"\r", b"\n"):
            i += 1
            continue

        if source.startswith(b"//", i):
            newline = source.find(b"\n", i)
            if newline == -1:
                return offset
            i = newline + 1
            continue

        if source.startswith(b"/*", i):
            end = source.find(b"*/", i + 2)
            if end == -1:
                return offset
            i = end + 2
            continue

        break

    if source[i:i + 1] == b";":
        return i + 1

    return offset


def extract_struct(filename, struct_name, clang_args=None):
    filename = str(Path(filename).resolve())
    target_file = Path(filename)

    source = target_file.read_bytes()

    index = cindex.Index.create()

    args = ["-x", "c", "-std=gnu11"] + (clang_args or [])
    tu = index.parse(filename, args=args)

    struct = find_struct(tu, struct_name, target_file)

    if struct is None:
        print(f"Struct '{struct_name}' not found.", file=sys.stderr)
        return

    tokens = list(struct.get_tokens())

    opening_index = next(
        (i for i, token in enumerate(tokens) if token.spelling == "{"),
        None
    )

    if opening_index is None:
        print(f"Could not find opening brace for '{struct_name}'.",
              file=sys.stderr)
        return

    depth = 0
    closing_token = None
    closing_index = None

    for i in range(opening_index, len(tokens)):
        token = tokens[i]

        if token.spelling == "{":
            depth += 1

        elif token.spelling == "}":
            depth -= 1

            if depth == 0:
                closing_token = token
                closing_index = i
                break

    if closing_token is None:
        print(f"Could not find closing brace for '{struct_name}'.",
              file=sys.stderr)
        return

    start_offset = tokens[0].extent.start.offset

    end_offset = closing_token.extent.end.offset

    if struct.kind == cindex.CursorKind.TYPEDEF_DECL:
        semicolon = next(
            (
                token for token in tokens[closing_index + 1:]
                if token.spelling == ";"
            ),
            None
        )

        if semicolon:
            end_offset = semicolon.extent.end.offset

    else:
        end_offset = find_declaration_end(source, end_offset)

    output_start = source.rfind(b"\n", 0, start_offset) + 1

    start_line = source.count(b"\n", 0, start_offset) + 1
    end_line = source.count(b"\n", 0, end_offset) + 1

    sys.stdout.buffer.write(source[output_start:end_offset])

    if not source[output_start:end_offset].endswith(b"\n"):
        sys.stdout.buffer.write(b"\n")



if __name__ == "__main__":
    if len(sys.argv) < 3:
        print(f"Usage: {sys.argv[0]} file.c struct_name [clang arguments...]")
        sys.exit(1)

    extract_struct(
        sys.argv[1],
        sys.argv[2],
        sys.argv[3:]
    )
