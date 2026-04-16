import Image

im = Image.open("loading.png")

imW, imH = im.size

txt = open("loading.h", "w")

txt.write("#define LOADING_WIDTH	%d\n" % imW)
txt.write("#define LOADING_HEIGHT	%d\n" % imH)
txt.write("static const __u8 g_loadingBuf[] = {\n")

bit = 0
byte = 0
for h in range(imH):
    txt.write("\n")
    for w in range(imW):
        r, g, b, a = im.getpixel((w,h))
        if a <> 0:
            byte |= (1<<bit)

        bit += 1
        if bit == 8:
            txt.write(str(hex(byte)))
            txt.write(", ")
            bit = 0
            byte = 0

txt.write("\n};\n")

txt.close()
