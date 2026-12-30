"""Keep the compiler's IR intact and let fm1-base retain its optimized IR for stack checks."""
from shutil import copyfile
from sys import argv

copyfile(argv[1], argv[2])
