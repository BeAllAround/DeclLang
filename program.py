
from time import time

i = 0


start = time()

while(i < 1000000):

    i = i + 1

print(i, time() - start)
