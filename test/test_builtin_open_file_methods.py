def main():
    path: str = "pycpp_tmp_open_file_methods.txt"
    with open(path, "w+") as f:
        f.write("abcdef")
        f.seek(2)
        print(f.truncate())
        f.seek(0)
        print(f.read())
        print(f.readable())
        print(f.writable())
        print(f.seekable())

    with open(path, "r") as f:
        print(f.readable())
        print(f.writable())
        print(f.seekable())
        caught: bool = False
        try:
            f.truncate()
        except Exception as err:
            caught = True
        if caught:
            print("closed-ok")
