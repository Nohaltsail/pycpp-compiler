def main():
    values: set[int] = {1, 2}
    values.add(3)
    values.remove(1)
    merged = values.union({4})
    merged.update({5})
