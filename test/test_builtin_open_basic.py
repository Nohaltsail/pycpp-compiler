def main():
    with open("pycpp_tmp_io.txt", "w") as f:
        f.write("hello")

    with open("pycpp_tmp_io.txt", "r") as f:
        print(f.read())
