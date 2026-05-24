def main():
    items: list[int] = [1, 2, 2, 4]
    items.extend([5, 6])
    print(items[0])

    print(items.pop())
    print(items.pop(0))

    items.remove(2)
    print(items[0])

    print(items.index(2))
    print(items.count(2))

    copied = items.copy()
    print(copied[0])

    items.reverse()
    print(items[0])

    items.sort()
    print(items[0])

    items.clear()
    print(items == [])
