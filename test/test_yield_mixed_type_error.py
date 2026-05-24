def bad_gen():
    yield 1
    yield "a"


def main():
    for x in bad_gen():
        print(x)
