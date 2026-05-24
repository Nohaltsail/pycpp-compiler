def main():
    values: set[int] = {1, 2}
    try:
        values.remove(3)
        print("bad")
    except Exception as e:
        print("ok")
