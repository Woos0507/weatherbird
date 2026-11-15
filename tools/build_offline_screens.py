"""Build native 160x128 RGB565 screens: clock, sun, rain, cloud.

The supplied images are square. Keep the original weather icons and reflow their
captions into larger Korean text for the actual landscape TFT. No font library,
network, filesystem or original PNG is needed on the microcontroller.
"""
from pathlib import Path
import argparse
from PIL import Image, ImageDraw, ImageFont
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
DEST = ROOT/'outputs/메이커톤/WeatherBird_Offline_C3'
FONT = '/System/Library/Fonts/AppleSDGothicNeo.ttc'

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--font', default=FONT)
    args = parser.parse_args()
    frames = DEST/'assets/frames'
    frames.mkdir(parents=True, exist_ok=True)

    def caption(image, value, top, size):
        draw = ImageDraw.Draw(image)
        while True:
            font = ImageFont.truetype(args.font, size, index=6)
            box = draw.textbbox((0,0), value, font=font)
            if box[2]-box[0] <= 152 or size <= 10:
                break
            size -= 1
        x = (160-(box[2]-box[0]))//2-box[0]
        draw.text((x,top-box[1]),value,font=font,fill='white')
        assert top+box[3]-box[1] <= 128

    def icon(image, name, width, height, top):
        source = Image.open(DEST/'assets/source'/f'{name}.png').convert('RGB')
        upper = source.crop((0,0,source.width,int(source.height*.74)))
        mask = np.any(np.asarray(upper)>32,axis=2)
        yy,xx = np.where(mask)
        crop = upper.crop((int(xx.min()),int(yy.min()),int(xx.max()+1),int(yy.max()+1)))
        crop.thumbnail((width,height), Image.Resampling.LANCZOS)
        image.paste(crop,((160-crop.width)//2,top+(height-crop.height)//2))

    images=[]
    clock=Image.new('RGB',(160,128),'black')
    caption(clock,'10:21',25,52)
    caption(clock,'미세먼지 농도',89,17)
    caption(clock,'좋음',110,19)
    images.append(('CLOCK',clock))
    sun=Image.new('RGB',(160,128),'black')
    icon(sun,'sun',72,72,5)
    caption(sun,'좋은 날씨예요!',96,20)
    images.append(('SUN',sun))
    rain=Image.new('RGB',(160,128),'black')
    icon(rain,'rain',76,73,2)
    caption(rain,'비가 와요!',84,19)
    caption(rain,'우산을 챙겨요.',107,18)
    images.append(('RAIN',rain))
    cloud=Image.new('RGB',(160,128),'black')
    icon(cloud,'cloud',100,66,12)
    caption(cloud,'구름이',85,20)
    caption(cloud,'껴있어요!',108,19)
    images.append(('CLOUD',cloud))

    header='#pragma once\n#include <Arduino.h>\n// Generated user-approved demo screens; fixed clock image is 10:21.\n'
    for name,image in images:
        image.save(frames/f'{name.lower()}.png')
        rgb=np.asarray(image,dtype=np.uint16)
        packed=((rgb[:,:,0]>>3)<<11)|((rgb[:,:,1]>>2)<<5)|(rgb[:,:,2]>>3)
        values=packed.flatten().tolist()
        assert len(values)==160*128
        header+=f'const uint16_t SCREEN_{name}[160 * 128] PROGMEM = {{\n'
        header+='\n'.join('  '+','.join(f'0x{v:04x}' for v in values[i:i+16])+',' for i in range(0,len(values),16))
        header+='\n};\n'
    header+='constexpr uint8_t SCREEN_COUNT = 4;\n'
    header+='const uint16_t *const SCREEN_IMAGES[SCREEN_COUNT] = {SCREEN_CLOCK,SCREEN_SUN,SCREEN_RAIN,SCREEN_CLOUD};\n'
    header+='const char *const SCREEN_NAMES[SCREEN_COUNT] = {"CLOCK","SUN","RAIN","CLOUD"};\n'
    (DEST/'Screens.h').write_text(header)
    sheet=Image.new('RGB',(160*2,128*2),'black')
    for i,(_,image) in enumerate(images):sheet.paste(image,((i%2)*160,(i//2)*128))
    sheet.resize((960,768),Image.Resampling.NEAREST).save(ROOT/'outputs/weatherbird-screen-cycle-preview.png')
    print('Built four Korean screens; RGB565 total:',4*160*128*2,'bytes')

if __name__=='__main__':main()
