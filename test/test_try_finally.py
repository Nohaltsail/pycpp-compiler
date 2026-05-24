def compute() -> int:
    try:
        return 5
    finally:
        print("cleanup")


def main():
    print(compute())
