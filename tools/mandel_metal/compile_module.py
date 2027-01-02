import subprocess
import os
from torch.utils.cpp_extension import load

sdk_path = subprocess.check_output(["xcrun", "--show-sdk-path"], text=True).strip()
out_dir = os.path.join(os.path.dirname(__file__), "build")

ext = load(
    name="custom_metal_mandel",
    sources=[os.path.join(os.path.dirname(__file__) , 'mandel.mm')],  # Your custom Objective-C++ file
    build_directory=out_dir,
    extra_cflags=[
        "-std=c++17",
        "-stdlib=libc++",
        "-isysroot",
        sdk_path,
    ],
    extra_ldflags=[
        "-isysroot",
        sdk_path,
    ],
    verbose=True,
)