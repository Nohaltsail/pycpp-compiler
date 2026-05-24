async def add_async(a: int, b: int) -> int:
    return a + b


async def compute() -> int:
    return await add_async(4, 5)


def main():
    print(compute())
