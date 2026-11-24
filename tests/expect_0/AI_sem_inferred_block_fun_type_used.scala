import ifj26.*

def g(a: Int) =
  val b = a * 2
  b + 1

@main def main(): Unit =
  val x = g(3)
  val y = x - 1
  ()
