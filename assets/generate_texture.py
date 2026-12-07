from PIL import Image, ImageDraw
from pathlib import Path
import random

random.seed(42)

W, H = 256, 512

img = Image.new("RGB", (W, H))
pixels = img.load()

# Asphalt with subtle noise
for y in range(H):
    for x in range(W):
        noise = random.randint(-8, 8)

        pixels[x, y] = (
            55 + noise,
            59 + noise,
            65 + noise
        )

draw = ImageDraw.Draw(img)

# White boundary markings
draw.rectangle(
    (12, 0, 17, H - 1),
    fill=(220, 220, 220)
)

draw.rectangle(
    (W - 18, 0, W - 13, H - 1),
    fill=(220, 220, 220)
)

# Yellow dashed centerline
for y in range(0, H, 128):

    draw.rectangle(
        (W // 2 - 3, y + 24,
         W // 2 + 3, y + 87),
        fill=(245, 200, 70)
    )

output = Path(__file__).parent

img.save(output / "road.png")
img.save(output / "road.jpg", quality=95)

print("Generated road.png and road.jpg")
