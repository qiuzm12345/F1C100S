import os

dll = open("sdl.dll", "rb")
dllData = dll.read()
dll.close()

dll = open("..\\EricInstall\\sdl.h", "wb")

dll.write("static const __u8 g_dll[] = {\r\n")
for i in range(len(dllData)):
    if i%16 == 0:
        dll.write("\r\n");
    dll.write(("0x%02x, " % ord(dllData[i])))
dll.write("};\r\n")

dll.close()



lib = open("eric.lib", "rb")
libData = lib.read()
lib.close()

lib = open("..\\EricInstall\\eric.h", "wb")

lib.write("static const __u8 g_lib[] = {\r\n")
for i in range(len(libData)):
    if i%16 == 0:
        lib.write("\r\n");
    lib.write(("0x%02x, " % ord(libData[i])))
lib.write("};\r\n")

lib.close()


print "OK!"

os.system("pause")
