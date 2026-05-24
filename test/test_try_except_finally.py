def main():
    try:
        raise "boom"
    except Exception as err:
        print("caught")
    finally:
        print("cleanup")
