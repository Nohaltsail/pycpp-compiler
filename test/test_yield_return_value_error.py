def bad_gen():
    yield 1
    return 2


def main():
    for x in bad_gen():
        print(x)
