def gen_numbers():
    yield 4
    yield 5


def main():
    xs = gen_numbers()
    for x in xs:
        print(x)
