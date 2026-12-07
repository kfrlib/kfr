#!/usr/bin/env python
from __future__ import print_function

import fnmatch
import os
import subprocess
import sys
import glob

def list_sources(name, searchpath, masks, exclude = []):
    global cmake
    path = os.path.join(os.path.dirname(os.path.realpath(__file__)), searchpath)
    filenames = []
    for root, dirnames, files in os.walk(path, path):
        for mask in masks:
            for filename in fnmatch.filter(files, mask):
                if filename not in exclude:
                    filenames.append(os.path.relpath(os.path.join(root, filename), path).replace('\\','/'))

    cmake += """
set(
    """ + name + """
    """ + "\n    ".join(['${PROJECT_SOURCE_DIR}/' + searchpath + '/' + f for f in filenames]) + """
)

    """

cmake = """
# Auto-generated file. Do not edit
# Use update-sources.py
"""

list_sources("KFR_HDR", "include", ['*.hpp', '*.h'])
list_sources("KFR_SIMD_HDR", "include/kfr/simd", ['*.hpp', '*.h'])
list_sources("KFR_MATH_HDR", "include/kfr/math", ['*.hpp', '*.h'])
list_sources("KFR_BASE_HDR", "include/kfr/base", ['*.hpp', '*.h'])
list_sources("KFR_DSP_HDR", "include/kfr/dsp", ['*.hpp', '*.h'])
list_sources("KFR_IO_HDR", "include/kfr/io", ['*.hpp', '*.h'])
list_sources("KFR_AUDIO_HDR", "include/kfr/audio", ['*.hpp', '*.h'])
list_sources("KFR_RUNTIME_HDR", "include/kfr/runtime", ['*.hpp', '*.h'])
list_sources("KFR_DFT_SRC", "src/dft", ['*.cpp'])
list_sources("KFR_DSP_SRC", "src/dsp", ['*.cpp'])
list_sources("KFR_IO_SRC", "src/io", ['*.cpp'])
list_sources("KFR_AUDIO_SRC", "src/audio", ['*.cpp'])
list_sources("KFR_UNITTEST_SRC", "tests/unit", ['*.cpp'])

examples_path = os.path.join(os.path.dirname(os.path.realpath(__file__)), 'examples')
excluded_examples = {'biquads', 'ccv', 'dft', 'fir', 'iir', 'window', 'sample_rate_conversion'}
examples = sorted(os.path.splitext(os.path.basename(path))[0]
                  for path in glob.glob(os.path.join(examples_path, '*.cpp'))
                  if os.path.isfile(path) and os.path.splitext(os.path.basename(path))[0] not in excluded_examples)
cmake += "\nset(\n    KFR_EXAMPLES\n    " + "\n    ".join(examples) + "\n)\n"

with open(os.path.join(os.path.dirname(os.path.realpath(__file__)), 'sources.cmake'), "w") as f:
    f.write(cmake)
