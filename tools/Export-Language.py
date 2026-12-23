"""Build one Overseer language pack from a translation workbook or text.tsv."""
import argparse
from pathlib import Path
import re
import zipfile
from patch_ui import LEGACY, catalog

PATCH_UI = catalog()

SHEETS = {"Help", "Dialogue", "Movie cues", "Room cues", "Other cues", "Item names",
          "Faxes", "Documents", "Hints", "Puzzle logic", "Topics", "People",
          "Locations", "Patch UI", "Omnibus UI", "Interface", "Dialogs", "Key names"}


def validate(key, source, value):
    value.encode("cp1252")
    if not re.fullmatch(r"[\w.-]{1,80}", key, re.ASCII):
        raise ValueError("invalid ID")
    if not source.strip() or source in ("^1", "^2"):
        raise ValueError("reserved marker")
    if source.count("~") != value.count("~"):
        raise ValueError("preserve ~ separators")
    if key == "OV-startup-31-0":
        if len(value) > 1800 or re.search(r"[\t%^]", value):
            raise ValueError("invalid compatibility warning")
        return value.replace("\r\n", "\n").replace("\n", r"\n").replace("\r", r"\r")
    if key.startswith("HELP-"):
        if not re.fullmatch(r"HELP-\d{1,4}-(title|body)", key):
            raise ValueError("invalid help ID")
        if key.endswith("-body"):
            if not value.startswith(("\\*|", "\n")) or len(value)>16384:
                raise ValueError("invalid help article")
            if set(re.findall(r"\^(\d+)\^", source)) != set(re.findall(r"\^(\d+)\^", value)):
                raise ValueError("preserve help links")
        elif len(value)>255 or re.search(r"[\t\r\n]", value):
            raise ValueError("invalid help title")
        return value.replace("\\", "\\\\").replace("\r", r"\r").replace("\n", r"\n").replace("\t", r"\t")
    limit = 480
    if "-EN-" not in key:
        if key in ("STR-16017", "STR-16018"):
            if any(not re.fullmatch(r"[^%^\r\n\t\\]*%s[^%^\r\n\t\\]*", t) for t in (source, value)):
                raise ValueError("preserve exactly one room name placeholder")
        elif any(c in source + value for c in "%^"):
            raise ValueError("reserved formatting")
        if not key.startswith("STR-") and re.search(r"[\r\n\t]|\\[rnt]", value):
            raise ValueError("single line only")
    if key.startswith(("DLG-", "OV-")):
        limit = 127
    if key in PATCH_UI:
        limit = PATCH_UI[key][1]
    elif key.startswith("UI-"):
        raise ValueError("unknown patch label")
    if key.startswith("STR-"):
        number = int(key[4:])
        limit = 1023 if 9000 <= number <= 9032 else 255
        if number in (16017, 16018):
            limit = 127
        if value.startswith("Invalid"):
            raise ValueError("reserved missing label")
        if 630 <= number <= 634 and not re.fullmatch(r"[A-Za-z0-9 ]{1,20}", value):
            raise ValueError("grid requires up to 20 plain letters, digits or spaces")
        if 4000 <= number < 7000:
            limit = 48
        if 10000 <= number < 12000:
            limit = 64
        if 400 <= number < 700 and not 630 <= number <= 634:
            if 640 <= number <= 645:
                pattern = r"[A-Za-z0-9 ]{1,25}"
            elif 500 <= number <= 507:
                pattern = r"[A-Za-z]{1,9}"
            elif 620 <= number <= 623:
                pattern = r"[A-Za-z]{1,18}"
            elif number == 510:
                pattern = r"[A-Za-z]{5}"
            elif number == 540:
                pattern = r"[A-Za-z]{1,15}"
            else:
                raise ValueError("protected puzzle data")
            if not re.fullmatch(pattern, value):
                raise ValueError("answer must match " + pattern)
    if len(value) > limit:
        raise ValueError(f"exceeds {limit} characters")
    return value.replace("\r\n", "\n").replace("\n", r"\n").replace("\r", r"\r").replace("\t", r"\t")


def package(dest, language, data, art):
    """Build one deterministic, directly readable player file."""
    import struct
    import tempfile

    def write(z, key, content):
        z.writestr(zipfile.ZipInfo(key), content, compress_type=zipfile.ZIP_STORED)

    if art is not None and not art.is_dir():
        raise ValueError(f"Missing art directory {art}")
    images = sorted(p for p in art.iterdir() if p.suffix.lower() in (".gif", ".bmp")) if art else []
    if len(images) > 8191:
        raise ValueError("Too many images")
    dest.parent.mkdir(exist_ok=True, parents=True)
    with tempfile.TemporaryDirectory(dir=dest.parent) as tmp:
        path = Path(tmp) / dest.name
        with zipfile.ZipFile(path, "w", allowZip64=False) as z:
            z.comment = f"Overseer-lang-v1:{language}".encode("ascii")
            write(z, "text.tsv", data)
            seen = set()
            for pic in images:
                gif = pic.suffix.lower() == ".gif"
                key = (pic.name if gif else pic.stem).upper()
                if key in seen or not re.fullmatch(r"[A-Z0-9_. -]{1,90}", key):
                    raise ValueError(f"Duplicate or invalid image name {pic.name}")
                seen.add(key)
                if gif:
                    if not 781 <= pic.stat().st_size <= 18*1024*1024:
                        raise ValueError(f"Invalid GIF size {pic.name}")
                    image = pic.read_bytes()
                    w, h = struct.unpack_from("<HH", image, 6)
                    if (image[:6] not in (b"GIF87a", b"GIF89a") or image[10]&0x87 != 0x87
                            or not 0<w<=4096 or not 0<h<=4096 or image[-1]!=0x3b):
                        raise ValueError(f"Expected a GIF with a 256-color global palette {pic.name}")
                    write(z, f"art/{key}", image)
                    continue
                if not 1078 <= pic.stat().st_size <= 18*1024*1024:
                    raise ValueError(f"Invalid image size {pic.name}")
                bmp = pic.read_bytes()
                start, header, w, h, planes, bits, compression = struct.unpack_from("<IIiiHHI", bmp, 10)
                colors = struct.unpack_from("<I", bmp, 46)[0]
                if (bmp[:2]!=b"BM" or header!=40 or not 0<w<=4096 or not 0<abs(h)<=4096
                        or (planes, bits, compression)!=(1,8,0) or colors not in (0,256)
                        or start<1078 or start+((w+3)&~3)*abs(h)>len(bmp)):
                    raise ValueError(f"Invalid indexed bitmap {pic.name}")
                write(z, f"art/{key}.bmp", bmp)
                if z.fp.tell()>512*1024*1024:
                    raise ValueError("Pack exceeds 512 MiB")
        if path.stat().st_size>512*1024*1024:
            raise ValueError("Pack exceeds 512 MiB")
        path.replace(dest)
    return len(images)


def workbook_text(path, parser, supplement=None, ui_base=None, language=None):
    import openpyxl
    book = openpyxl.load_workbook(path, read_only=True)
    rows = {}
    errors = []
    if "Dialogue" not in book.sheetnames:
        parser.error("Expected an Overseer workbook with a Dialogue sheet")
    sheets = [sheet for sheet in book if sheet.title in SHEETS]
    if ui_base:
        # Restrict the update to patch UI. Do not reintroduce previously
        # rejected dialogue or replace a pack containing art with text alone.
        with zipfile.ZipFile(ui_base) as z:
            if (z.namelist() != ["text.tsv"] or z.getinfo("text.tsv").file_size > 8*1024*1024
                    or z.comment != f"Overseer-lang-v1:{language}".encode()):
                parser.error("Expected a matching text-only language pack")
            for line in z.read("text.tsv").decode("utf-8-sig").split("\n"):
                if not line or line.startswith("#"):
                    continue
                key, sep, text = line.partition("\t")
                if not sep or key in rows:
                    parser.error("Invalid base translation row")
                if key.startswith("DLG-") or (key not in PATCH_UI and key not in LEGACY and not key.startswith("OV-startup-")):
                    rows[key] = text
        sheets = [book["Omnibus UI"]]
        if "Patch UI" in book.sheetnames:
            sheets.append(book["Patch UI"])
    extra = None
    if supplement:
        extra = openpyxl.load_workbook(supplement, read_only=True)
        if "Patch UI" not in extra.sheetnames:
            parser.error("Expected a Patch UI sheet in the supplement")
        sheets.append(extra["Patch UI"])
    base_dialogs = {key for key in rows if key.startswith('DLG-')}
    for sheet in sheets:
        for row in sheet.iter_rows(min_row=3, max_col=4):
            key, source, value, status = (cell.value for cell in row)
            if sheet.title == "Patch UI" and key in base_dialogs:
                # Only replace dialog rows actually owned by this supplement.
                if key in PATCH_UI and PATCH_UI[key][0] == source:
                    base_dialogs.remove(key)
                    rows.pop(key)
            if value is None or not str(value).strip() or str(status).strip().lower() == "hold":
                continue
            try:
                if key in LEGACY:
                    key = LEGACY[key]
                    if source != PATCH_UI[key][0]:
                        raise ValueError("legacy UI source changed")
                    if rows.get(key) == value:
                        continue
                if sheet.title == "Omnibus UI" and source == value:
                    continue
                if sheet.title == "Patch UI":
                    if key not in PATCH_UI or PATCH_UI[key][0] != source:
                        raise ValueError("unknown or outdated UI source")
                    if value == source:
                        continue
                if row[2].data_type in ("f", "e") or key in rows:
                    raise ValueError("formula, error or duplicate ID")
                rows[key] = validate(str(key), str(source or ""), str(value))
            except ValueError as exc:
                errors.append(f"{sheet.title} {key} {exc}")
    book.close()
    if extra:
        extra.close()
    if errors:
        parser.error("\n".join(errors))
    return "# ID\tTranslation\n" + "".join(f"{k}\t{v}\n" for k, v in rows.items())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("workbook", type=Path)
    parser.add_argument("--language", required=True, choices=["fr", "de", "es", "it"])
    parser.add_argument("--output", type=Path, required=True, help="staging folder above DATA")
    parser.add_argument("--art", type=Path, help="directory of approved indexed GIF or BMP images")
    parser.add_argument("--supplement", type=Path, help="additional Patch UI workbook")
    parser.add_argument("--ui-base", type=Path, help="refresh only UI in a previous text-only pack")
    args = parser.parse_args()
    dest = args.output / "DATA" / "LANG" / (args.language + ".zip")
    if args.workbook.suffix.lower() == ".tsv":
        if args.supplement or args.ui_base:
            parser.error("UI updates require an XLSX workbook")
        data = args.workbook.read_text(encoding="utf-8-sig")
        source = args.workbook.parent
    else:
        source = args.workbook.parent / "DATA" / "LANG" / args.language
        data = workbook_text(args.workbook, parser, args.supplement, args.ui_base, args.language)
    if not args.ui_base and args.art is None and (source / "art").is_dir():
        args.art = source / "art"
    if len(data.encode("utf-8")) > 8 * 1024 * 1024:
        parser.error("Pack exceeds 8 MiB")
    try:
        images = package(dest, args.language, data.encode("utf-8"), args.art)
    except (ValueError, OSError) as exc:
        parser.error(str(exc))
    print(f"Pack written to {dest} with {images} images")


if __name__ == "__main__":
    main()
