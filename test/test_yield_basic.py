def gen_numbers():
    yield 1
    yield 2


def main():
    for x in gen_numbers():
        print(x)
