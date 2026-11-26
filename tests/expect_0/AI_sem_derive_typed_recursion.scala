import ifj26.*

@main def main(): Unit =
  val x = count(3)
  print(x)

def count(n: Int): Int =
  if n < 1 then
    return 0
  else
    val m = n - 1
    return count(m)
