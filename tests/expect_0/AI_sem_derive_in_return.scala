import ifj26.*

@main def main(): Unit =
  val x = wrapper()
  print(x)

def wrapper(): Int =
  return later()

def later() = 3
