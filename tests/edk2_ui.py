#!/usr/bin/env python3
"""Exercise EDK II GOP, F10 and F12 using real QMP keyboard input."""
import kotl_efi as e
from kotl_ui import ui
from kotl_setup import navigate
flash=e.ROOT/'build/edk2-flash/kotl-edk2-flash.bin'
image=e.disk('edk2-ui',(e.ROOT/'build/edk2/ALPHASMOKE.EFI').read_bytes())
args=['-bios',str(flash),*e.nvme(image)]
required=('PASS: EDK II ALPHA64 application and protocol ABI','EDK II EFI application returned')
ui('edk2-f10',args,setup=True,complete=False,
   actions=navigate((),screenshot='edk2-firmware-setup.ppm'),required=required,
   splash=e.OUT/'edk2-boot-logo.ppm')
ui('edk2-f12',args,complete=False,screenshot=True,required=required)
print('EDK II GOP, F10 setup and F12 boot selection passed.',flush=True)

# Read the real GOP capture without requiring an image library.
def frame(name, width=1024, height=768):
    magic, dimensions, maximum, rgb = (e.OUT/name).read_bytes().split(b'\n', 3)
    assert (magic, dimensions, maximum) == (b'P6', f'{width} {height}'.encode(), b'255')
    assert len(rgb) == width * height * 3
    assert rgb[0::3] == rgb[1::3] == rgb[2::3], name
    return rgb[0::3]


def check_logo(name, width, height):
    pixels = frame(name, width, height)
    scale = 2 if height >= 1440 else 1
    expected = (e.ROOT/'firmware/kotl/font/logo-gray.bin').read_bytes()
    left, top = (width - 288 * scale) // 2, (height - 106 * scale) // 2
    for y in range(height):
        row = pixels[y * width:(y + 1) * width]
        if top <= y < top + 106 * scale:
            offset = ((y - top) // scale) * 288
            expected_row = b''.join(bytes([gray]) * scale for gray in expected[offset:offset + 288])
            assert row[left:left + 288 * scale] == expected_row
            assert not any(row[:left] + row[left + 288 * scale:])
        else:
            assert not any(row)


check_logo('edk2-boot-logo.ppm', 1024, 768)
for menu in ('edk2-firmware-setup.ppm', 'boot-settings.ppm'):
    pixels = frame(menu)
    assert pixels.count(0) > len(pixels) * 0.90, menu
    assert 255 in pixels, menu
print('Centered Kotl splash and black F10/F12 menus passed.', flush=True)

for width, height in ((1920, 1080), (2560, 1440), (3840, 2160)):
    splash = f'edk2-boot-logo-{height}.ppm'
    ui(f'edk2-display-{height}', args, complete=False, required=required, splash=e.OUT/splash,
       display=f'bochs-display,addr=2,vgamem=32M,refresh_rate=50000,xres={width},yres={height}')
    check_logo(splash, width, height)
print('1920x1080, 2560x1440 and 3840x2160 splash captures passed.', flush=True)
