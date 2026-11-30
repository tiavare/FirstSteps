def fibonacci(n):
    """Yield the first n Fibonacci numbers, starting with 0, 1."""
    a, b = 0, 1
    for _ in range(n):
        yield a
        a, b = b, a + b


#
# new comment here
#

if __name__ == "__main__":
    for i, value in enumerate(fibonacci(100)):
        print(f"{i}: {value}")
