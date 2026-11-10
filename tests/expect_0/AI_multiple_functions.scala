import ifj26.*

def one(): Int = 1

def twice(n: Int): Int =
  return n * 2

def greet(name: String): Unit =
  return

@main def run(): Unit =
  val a = one()
  val b = twice(a)
  greet("bob")
