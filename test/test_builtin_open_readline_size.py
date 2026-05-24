def main():
    with open("pycpp_tmp_readline_size.txt", "w") as f:
        f.write("hello\nworld")

    with open("pycpp_tmp_readline_size.txt", "r") as f:
        print(f.readline(2))
        print(f.readline())
