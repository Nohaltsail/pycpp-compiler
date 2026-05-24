def main():
    with open("pycpp_tmp_seek_tell.txt", "w+") as f:
        f.write("0123456789")
        f.seek(4)
        print(f.tell())
        print(f.read(2))
        print(f.tell())
