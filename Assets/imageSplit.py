from PIL import Image
import numpy as np

Image.MAX_IMAGE_PIXELS = 233280000 + 1

def load_image( infilename ) :
    img = Image.open( infilename )
    img.load()
    data = np.asarray( img, dtype="int32" )
    return data

def save_image( npdata, outfilename ) :
    img = Image.fromarray( np.asarray( np.clip(npdata,0,255), dtype="uint8"))
    img.save( outfilename )

data = load_image("worldmap_21600x10800.jpg")

l = data[:,:10800,:]
r = data[:,10800:,:]

save_image(l, "w1.jpg")
save_image(r, "w2.jpg")

data = load_image("heightmap_21600x10800.png")

l = data[:,:10800]
r = data[:,10800:]

save_image(l, "h1.png")
save_image(r, "h2.png")