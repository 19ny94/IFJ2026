import ifj26.*

@main def main(): Unit =
  val x = twice("a")
  print(x)

def twice(n: Int) = n + n
