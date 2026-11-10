import ifj26.*

@main def run(): Unit =
  var i = 0
  var s = 0
  while i < 10 do
    if i != 5 then
      s = s + i
    else
      s = s - 1
    i = i + 1
  val done = s
