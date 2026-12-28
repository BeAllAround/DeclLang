
def array(*args):
    return list(args)





log = []

def f(v):
    log.append(v)
    return v


i = 0

while (i < 3):
    h = {f(i) : f(i * 10), f(i + 100) : f(i * 10 + 1)}
    i = i + 1

print(log)
