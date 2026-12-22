# Regenerates the PC icons and installer pictures from the phone app's icon
import os
from PIL import Image, ImageDraw, ImageFont

here = os.path.dirname(os.path.abspath(__file__))
pc = os.path.dirname(here)
src = Image.open(os.path.join(pc, '..', 'Limelight', 'Images.xcassets', 'AppIcon.appiconset', '1024x icon.png')).convert('RGB')
RED = src.getpixel((10, 10))

# Rounded corners for Windows
mask = Image.new('L', src.size, 0)
ImageDraw.Draw(mask).rounded_rectangle((0, 0, 1023, 1023), radius=200, fill=255)
icon = src.convert('RGBA')
icon.putalpha(mask)
icon.save(os.path.join(pc, 'app', 'moonlight.ico'), sizes=[(s, s) for s in (16, 24, 32, 48, 64, 128, 256)])

font = lambda size, bold=True: ImageFont.truetype(r'C:\Windows\Fonts\%s' % ('segoeuib.ttf' if bold else 'segoeui.ttf'), size)
# Wizard side picture (164x314 at 100%) and corner picture (55x55), drawn at 2x
side = Image.new('RGB', (328, 628), (12, 12, 14))
side.paste(icon.resize((180, 180), Image.LANCZOS), (74, 150), icon.resize((180, 180), Image.LANCZOS))
d = ImageDraw.Draw(side)
d.text((164, 390), 'KDesk', font=font(60), fill=(255, 255, 255), anchor='mm')
d.text((164, 440), 'Ton PC, à distance', font=font(24, False), fill=(165, 168, 178), anchor='mm')
d.rectangle((0, 614, 328, 628), fill=RED)
side.save(os.path.join(here, 'wizard-side.bmp'))
small = Image.new('RGB', (110, 110), (255, 255, 255))
small.paste(icon.resize((100, 100), Image.LANCZOS), (5, 5), icon.resize((100, 100), Image.LANCZOS))
small.save(os.path.join(here, 'wizard-small.bmp'))
print('red #%02X%02X%02X' % RED)
