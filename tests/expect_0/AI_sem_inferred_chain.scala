import ifj26.*

def one() = 1

def two() =
  val a = one()
  a + 1

@main def main(): Unit =
  val x = two()
  val y = x * 10
  ()
