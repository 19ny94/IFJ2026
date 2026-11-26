import ifj26.*

@main def main(): Unit =
  val x = broken()
  print(x)

def broken() = 1 + "a"
