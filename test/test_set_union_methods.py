def main():
    base: set[int] = {1, 2}
    extra1: set[int] = {2, 3}
    extra2: set[int] = {4}

    merged = base | extra1
    merged.update(extra2)

    merged2 = base.union(extra1, extra2)
    merged2.update({5})

    base.update(extra1, extra2)
    base.update({6})
