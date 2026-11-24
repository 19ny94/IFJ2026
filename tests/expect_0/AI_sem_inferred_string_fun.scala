import ifj26.*

def greet(name: String) = "Hello " + name

@main def main(): Unit =
  val s = greet("IFJ")
  val t = s + "!"
  print(t)
