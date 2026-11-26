import ifj26.*

@main def main(): Unit =
  val a = later()
  val b = later()
  val c = a + b
  print(c)

def later() = 20
