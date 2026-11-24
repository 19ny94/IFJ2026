import ifj26.*

def f(a: Int): Int =
  val tmp = a + 1
  return tmp

def g(a: String): String =
  val tmp = a
  return tmp

@main def run(): Unit =
  val x = f(1)
  val y = g("s")
