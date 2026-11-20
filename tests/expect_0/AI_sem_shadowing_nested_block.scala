import ifj26.*

@main def run(): Unit =
  val x = 1
  if x < 2 then
    val x = "inner"
    val y = x
  else
    val y = x + 1
  val z = x * 2
