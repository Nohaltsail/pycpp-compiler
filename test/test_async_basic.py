async def add_async(a: int, b: int) -> int:
    return a + b


def main():
    print(add_async(2, 3))
