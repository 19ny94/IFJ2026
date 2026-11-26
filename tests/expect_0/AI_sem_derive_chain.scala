import ifj26.*

@main def main(): Unit =
  val x = first()
  val y = x + 1
  print(y)

def first() = second()

def second() =
  val z = 5
  z
