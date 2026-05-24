def compute() -> int:
    try:
        return 1
    finally:
        return 2


def main():
    print(compute())
