from PIL import Image, ImageDraw
S=512
img=Image.new('RGB',(S,S),(11,16,32)); d=ImageDraw.Draw(img)
# rounded panel
d.rounded_rectangle([36,36,476,476],radius=72,fill=(21,28,51),outline=(46,107,255),width=10)
# store awning stripes
for i in range(5):
    x=116+i*56
    d.polygon([(x,150),(x+56,150),(x+44,206),(x+12,206)],fill=(46,107,255) if i%2==0 else (232,236,248))
d.rectangle([116,206,396,222],fill=(126,162,255))
# bag/body
d.rounded_rectangle([146,222,366,410],radius=18,fill=(232,236,248))
# handle
d.arc([206,238,306,338],start=180,end=360,fill=(11,16,32),width=16)
# download arrow
d.polygon([(236,300),(276,300),(276,348),(306,348),(256,398),(206,348),(236,348)],fill=(46,107,255))
img.save('/home/hatch/workspace/mini-store/homebrew/store/pkg-source/sce_sys/icon0.png')
print('ok')
