async def add_async(a: int, b: int) -> int:
    return a + b


def main():
    print(await add_async(1, 2))
