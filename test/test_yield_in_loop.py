def gen_numbers(limit: int):
    for i in range(limit):
        yield i


def main():
    for x in gen_numbers(3):
        print(x)
