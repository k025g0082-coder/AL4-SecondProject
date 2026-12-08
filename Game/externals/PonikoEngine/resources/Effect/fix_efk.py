#!/usr/bin/env python3
"""
Effekseer .efkefc 絶対パス → 相対パス 変換スクリプト

INFO / EDIT / BIN_ チャンク内の UTF-16LE 長さ付き文字列を検出し、
長い絶対パス（または深い相対パス）のプレフィックスを削除して
相対パスに書き換えます。チャンクサイズも正しく更新します。

使い方:
  python fix_efk.py input.efkefc
  python fix_efk.py input.efkefc output.efkefc
  python fix_efk.py input.efkefc --prefix "../../../../../../../Downloads/Pierre01_130/Pierre01/"

  または drop_fix.bat に .efkefc をドラッグ＆ドロップ
"""

import struct
import sys
from pathlib import Path


def collect_path_candidates(data):
    """長さ付き UTF-16LE 文字列で、きれいなパスらしいものだけを収集"""
    candidates = []
    i = 0
    n = len(data)
    while i < n - 8:
        char_len = struct.unpack_from("<I", data, i)[0]
        if 8 < char_len < 300:
            byte_len = char_len * 2
            end = i + 4 + byte_len
            if end <= n:
                try:
                    s = data[i + 4 : end].decode("utf-16le")
                    clean = s.rstrip("\0")
                    if (clean
                        and all(c.isprintable() for c in clean)
                        and ("/" in clean or "\\" in clean)
                        and (clean.startswith("../") or clean.startswith("..\\")
                             or clean[0].isalpha() or clean.startswith(("./", ".\\", "/", "\\")))
                        and any(clean.lower().endswith(ext) for ext in (
                            ".png", ".jpg", ".jpeg", ".tga", ".bmp", ".dds",
                            ".wav", ".ogg", ".mp3",
                            ".efkmat", ".efkmodel", ".efkcurve", ".efkefc"
                        ))):
                        candidates.append((i, char_len, s, clean))
                except (UnicodeDecodeError, ValueError):
                    pass
        i += 1
    return candidates


def detect_prefix(paths):
    """複数のパスから、ファイル名を残しつつ長い共通ディレクトリを削るプレフィックスを検出"""
    if not paths:
        return None
    # ディレクトリ部分のみで共通を取る
    dirs = []
    for p in paths:
        p = p.replace("\\", "/")
        if "/" in p:
            dirs.append(p.rsplit("/", 1)[0] + "/")
        else:
            dirs.append("")
    common = dirs[0]
    for d in dirs[1:]:
        while common and not d.startswith(common):
            common = common[:-1]
    if not common or common.count("/") < 2:
        return None

    # 末尾の「Texture/」や「Model/」などのリソースフォルダは残したいので1段戻す
    # （共通が .../Pierre01/Texture/ なら .../Pierre01/ にする）
    parts = [x for x in common.rstrip("/").split("/") if x]
    if len(parts) >= 2:
        # 最後のディレクトリ名が一般的なリソース名なら残す
        last = parts[-1].lower()
        if last in ("texture", "textures", "tex", "model", "models", "material", "materials",
                    "sound", "sounds", "audio", "curve", "curves", "resource", "resources"):
            common = "/".join(parts[:-1]) + "/"
    return common if common.count("/") >= 2 else None


def fix_efkefc_paths(input_path, output_path=None, prefix_to_remove=None, dry_run=False):
    input_path = Path(input_path)
    if not input_path.exists():
        print(f"エラー: '{input_path}' が見つかりません。")
        return False

    if output_path is None:
        output_path = input_path.with_name(input_path.stem + "_fixed" + input_path.suffix)
    else:
        output_path = Path(output_path)

    with open(input_path, "rb") as f:
        data = bytearray(f.read())

    original_size = len(data)
    print(f"入力: {input_path} ({original_size} bytes)")

    if data[0:4] != b"EFKE":
        print("警告: EFKE マジックが見つかりません。続行しますが結果は保証されません。")

    chunks = []
    offset = 8
    while offset + 8 <= len(data):
        magic = bytes(data[offset:offset + 4])
        size = struct.unpack_from("<I", data, offset + 4)[0]
        if size <= 0 or offset + 8 + size > len(data) + 8:
            break
        chunks.append({"magic": magic, "offset": offset, "size": size, "content_start": offset + 8})
        offset += 8 + size

    print("チャンク構造:")
    for c in chunks:
        print(f"  {c['magic'].decode('ascii', errors='replace')} @ {c['offset']} size={c['size']}")

    candidates = collect_path_candidates(data)
    print(f"\n検出されたパス文字列: {len(candidates)} 個")
    for _, _, _, clean in candidates:
        print(f"  {clean}")

    if not candidates:
        print("変換対象のパスが見つかりませんでした。")
        return False

    if prefix_to_remove is None:
        long_paths = [c[3] for c in candidates
                      if c[3].startswith("../") or c[3].startswith("..\\")
                      or ":/" in c[3] or ":\\" in c[3]
                      or c[3].count("/") + c[3].count("\\") >= 3]
        prefix_to_remove = detect_prefix(long_paths) if long_paths else None
        if not prefix_to_remove:
            print("\n自動検出できる長い共通プレフィックスがありません。")
            print("手動で指定してください:")
            print('  python fix_efk.py input.efkefc --prefix "../../../../../../../Downloads/xxx/"')
            return False
        print(f"\n自動検出プレフィックス: '{prefix_to_remove}'")
    else:
        print(f"\n指定プレフィックス: '{prefix_to_remove}'")

    prefix_char_len = len(prefix_to_remove)

    replacements = []
    for length_pos, char_len, full_str, clean in candidates:
        if full_str.startswith(prefix_to_remove):
            new_str = full_str[prefix_char_len:]
            replacements.append((length_pos, char_len, full_str, new_str))

    if not replacements:
        print(f"プレフィックス '{prefix_to_remove}' で始まるパスが見つかりませんでした。")
        return False

    replacements.sort(key=lambda x: x[0], reverse=True)
    print(f"置換対象: {len(replacements)} 箇所")

    removed_per_chunk = {c["magic"]: 0 for c in chunks}

    for length_pos, char_len, old_str, new_str in replacements:
        old_byte_len = char_len * 2
        new_str_bytes = new_str.encode("utf-16le")
        new_char_len = len(new_str)
        new_header = struct.pack("<I", new_char_len)
        new_block = new_header + new_str_bytes
        bytes_removed = (4 + old_byte_len) - len(new_block)

        region = b"???"
        for c in chunks:
            if c["content_start"] <= length_pos < c["content_start"] + c["size"]:
                region = c["magic"]
                removed_per_chunk[region] += bytes_removed
                break

        print(f"  [{region.decode('ascii', errors='replace')}] "
              f"{old_str.rstrip(chr(0))}  →  {new_str.rstrip(chr(0))}  "
              f"(-{bytes_removed} bytes)")

        if not dry_run:
            data[length_pos : length_pos + 4 + old_byte_len] = new_block

    if dry_run:
        print("\n(dry-run のため書き込みません)")
        return True

    cumulative_removed_before = 0
    for c in chunks:
        magic = c["magic"]
        orig_size = c["size"]
        removed = removed_per_chunk.get(magic, 0)
        new_size = orig_size - removed
        current_offset = c["offset"] - cumulative_removed_before
        if data[current_offset:current_offset + 4] != magic:
            print(f"警告: {magic} の位置がずれている可能性 @ {current_offset}")
        data[current_offset + 4:current_offset + 8] = struct.pack("<I", new_size)
        print(f"チャンク {magic.decode('ascii', errors='replace')} size: {orig_size} → {new_size}")
        cumulative_removed_before += removed

    expected = original_size - sum(removed_per_chunk.values())
    print(f"\nファイルサイズ: {original_size} → {len(data)} (期待値 {expected})")

    print("最終チャンク構造:")
    offset = 8
    while offset + 8 <= len(data):
        magic = bytes(data[offset:offset + 4])
        size = struct.unpack_from("<I", data, offset + 4)[0]
        end = offset + 8 + size
        print(f"  {magic} size={size} (〜{end})")
        if size < 0 or end > len(data) + 4:
            print("  → 不正")
            break
        offset = end

    with open(output_path, "wb") as f:
        f.write(data)
    print(f"\n保存しました: {output_path}")
    return True


def main():
    args = sys.argv[1:]
    if not args:
        print(__doc__)
        sys.exit(1)

    input_file = None
    output_file = None
    prefix = None
    dry_run = False

    i = 0
    while i < len(args):
        a = args[i]
        if a in ("--prefix", "-p") and i + 1 < len(args):
            prefix = args[i + 1]
            i += 2
        elif a in ("--dry-run", "-n"):
            dry_run = True
            i += 1
        elif a.startswith("-"):
            print(f"不明なオプション: {a}")
            sys.exit(1)
        else:
            if input_file is None:
                input_file = a
            elif output_file is None:
                output_file = a
            i += 1

    if not input_file:
        print("入力ファイルを指定してください。")
        sys.exit(1)

    ok = fix_efkefc_paths(input_file, output_file, prefix_to_remove=prefix, dry_run=dry_run)
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
