def main():
    with open("pycpp_tmp_readline_partial.txt", "w") as f:
        f.write("hello\nworld")

    with open("pycpp_tmp_readline_partial.txt", "r") as f:
        a: str = f.readline(2)
        b: str = f.readline()
        c: str = f.readline()
        print(a)
        print(len(b))
        print(c)
