import os


def main():
    root: str = "pycpp_tmp_os_ops"
    os.makedirs(root, True)
    print(os.path.isdir(root))

    cwd: str = os.getcwd()
    print(os.path.isabs(cwd))

    os.chdir(root)
    print(os.path.basename(os.getcwd()) == root)
    os.chdir("..")

    src: str = os.path.join(root, "a.txt")
    with open(src, "w") as f:
        f.write("abc")

    print(os.path.exists(src))
    print(os.path.isfile(src))

    dst: str = os.path.join(root, "b.txt")
    os.rename(src, dst)
    print(os.path.exists(dst))

    st: dict[str, int] = os.stat(dst)
    print(os.path.isfile(dst))

    rp: str = os.path.realpath(dst)
    rel: str = os.path.relpath(rp, os.getcwd())
    print(os.path.basename(rel))

    os.remove(dst)
    print(os.path.exists(dst) == False)

    envv: dict[str, str] = os.environ
    print(os.path.isabs(os.getcwd()))
