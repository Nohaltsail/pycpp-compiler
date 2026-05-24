def main():
    with open("pycpp_tmp_plus.txt", "w+") as f:
        f.write("abcdef")
        f.seek(0)
        print(f.read(3))
        print(f.tell())

    with open("pycpp_tmp_plus.txt", "r+") as f:
        print(f.read(2))
        f.seek(0)
        f.write("Z")
        f.seek(0)
        print(f.read())

    with open("pycpp_tmp_plus.txt", "a+") as f:
        f.write("!")
        f.seek(0)
        print(f.read())
