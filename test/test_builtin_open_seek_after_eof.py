def main():
    with open("pycpp_tmp_seek_after_eof.txt", "w+") as f:
        f.write("abc")
        f.seek(0)
        print(f.read())
        print(f.tell())
        f.seek(0)
        print(f.read(1))
