def main():
    try:
        try:
            raise "boom"
        finally:
            print("cleanup")
    except Exception as err:
        print("caught")
