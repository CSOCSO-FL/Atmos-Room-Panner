# Turns index.html into page_data.h (the page built into the exe). Run from the app folder after you change ../index.html:
#   python make_page_data.py
import sys
src = sys.argv[1] if len(sys.argv) > 1 else "../index.html"
d = open(src, "rb").read()
with open("page_data.h", "w") as f:
    f.write("// Generated from index.html by make_page_data.py. Do not edit by hand.\n#pragma once\n#include <cstddef>\n")
    f.write("static const unsigned char kPage[] = {\n")
    for i in range(0, len(d), 24):
        f.write(",".join(str(b) for b in d[i:i+24]) + ("," if i + 24 < len(d) else "") + "\n")
    f.write("};\nstatic const size_t kPageLen = sizeof(kPage);\n")
print("page_data.h written,", len(d), "bytes")
