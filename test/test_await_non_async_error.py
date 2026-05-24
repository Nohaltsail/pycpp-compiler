def add(a: int, b: int) -> int:
    return a + b


async def compute() -> int:
    return await add(1, 2)


def main():
    print(compute())
