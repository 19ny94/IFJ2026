import ifj26.*

@main def main(): Unit =
  val x = a()
  print(x)

def a() = b()

def b() = c()

def c() = a()
