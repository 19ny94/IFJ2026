import ifj26.*

@main def main(): Unit =
  val x = wrapper()
  print(x)

def wrapper(): Double = later()

def later() = 1.5
