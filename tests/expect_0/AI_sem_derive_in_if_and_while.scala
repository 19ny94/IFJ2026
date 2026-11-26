import ifj26.*

@main def main(): Unit =
  var i = 0
  while i < 3 do
    val step = one()
    i = i + step
  if i == 3 then
    val s = name()
    print(s)
  else
    print(i)

def one() = 1

def name() = "three"
