import os, shutil, subprocess, pathlib, re, json, base64, io
from PIL import Image, ImageDraw, ImageFont

root = pathlib.Path(__file__).resolve().parent.parent
d = root / "build"
d.mkdir(exist_ok=True)
img_dir = root / "docs" / "images"
img_dir.mkdir(parents=True, exist_ok=True)

subprocess.run(["node", str(root / "tests" / "test_ui.js")], cwd=root, check=True)

chrome = os.environ.get("CHROME_BIN") or shutil.which("google-chrome") or shutil.which("chromium") or "C:/Program Files/Google/Chrome/Application/chrome.exe"
cmd = [
    chrome,
    "--headless",
    "--user-data-dir=" + str(d / "chrome-test"),
    "--no-first-run",
    "--disable-gpu",
    "--disable-background-networking",
    "--window-size=440,960",
    "--screenshot=" + str(d / "ui.png"),
    "--dump-dom",
    (d / "ui.html").as_uri(),
]
r = subprocess.run(cmd, capture_output=True, timeout=20)
assert b'data-result="PASS-' in r.stdout, (re.findall(b'data-result="(.*?)"',r.stdout),r.stderr[-300:])

cases = json.loads(base64.b64decode(re.search(b'data-output="(.*?)"', r.stdout)[1]))
sheet = Image.new("RGB", (940, 2206), "#f3f1ea")
pen = ImageDraw.Draw(sheet)
font_path = os.environ.get("LABEL_FONT", "C:/Windows/Fonts/msyh.ttc")
font = ImageFont.truetype(font_path, 20) if pathlib.Path(font_path).exists() else ImageFont.load_default()
for i, o in enumerate(cases):
    x, y = 28 + i % 2 * 458, 14 + i // 2 * 274
    pen.text((x, y), o["name"], font=font, fill="#173b2e")
    img = Image.open(io.BytesIO(base64.b64decode(o["png"].split(",")[1])))
    if i < 16:
        sheet.paste(img.resize((424, 208), Image.Resampling.NEAREST), (x, y + 37))
    else:
        img.save(d / f"layout{i}.png")
    if "cache" in o: (d / f"cache{i}").write_bytes(base64.b64decode(o["cache"]))
    (d / f"web{i}").write_bytes(b"".join(base64.b64decode(p) for p in o["packets"]))
sheet.save(img_dir / "templates.png")
sheet.crop((0,1096,940,2206)).save(img_dir / "sky.png")
sheet.crop((28, 873, 452, 1081)).resize((848, 416), Image.Resampling.NEAREST).save(img_dir / "calendar-preview.png")

assert len(cases) == 27
subprocess.run(
    [
        "wsl", "--", "sh", "-c",
        "gcc -O2 -Wall -Wextra -Werror -fsanitize=undefined,bounds -iquote firmware/cc2510 tests/test_canvas.c -o build/test_canvas && build/test_canvas && build/test_canvas 15 48 20813",
    ],
    cwd=root,
    check=True,
)
for i in range(16):
    data = (d / f"pix{i}").read_bytes()
    assert len(data) == 212 * 104
    for j, v in enumerate(data):
        x, y = j % 212, j // 212
        r_px, g_px, b_px = sheet.getpixel((28 + i % 2 * 458 + x * 2, 51 + i // 2 * 274 + y * 2))
        if x >= 166 and y < 15:
            continue
        assert v == (2 if r_px > g_px + 40 else int(g_px < 128)), (i, x, y)
print("16 presets match the firmware outside the temperature area")
for i in range(16,27):
    data=(d/f"pix{i}").read_bytes()
    img=Image.open(d/f"layout{i}.png").convert("RGB")
    if img.width==104:
        img=img.transpose(Image.Transpose.ROTATE_90)
    for j,(r,g,b) in enumerate(img.getdata()):
        assert data[j]==(2 if r>g+40 else int(g<128)),(i,j%212,j//212,data[j],r,g,b)
print("11 picture, portrait and rotation cases match every firmware pixel")

factory = bytes(map(int, re.findall(r"\d+", (root / "firmware" / "cc2510" / "factory.h").read_text().split("={")[1])))
assert (d / "web0").read_bytes() == factory
print("Default web layout matches factory payload")
