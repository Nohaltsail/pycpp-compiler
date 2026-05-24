def main():
    with open(path="pycpp_tmp_open_keywords.txt", mode="w", encoding="utf-8") as f:
        f.write("hello")

    with open(file="pycpp_tmp_open_keywords.txt", mode="r", encoding="utf-8") as f:
        print(f.read())
