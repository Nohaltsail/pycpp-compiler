def bad_nonlocal():
    nonlocal missing
    print(1)


def main():
    bad_nonlocal()
