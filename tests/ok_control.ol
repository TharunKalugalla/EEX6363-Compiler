class C {
  public func f(x: integer, y: float) => void ;
} ;

implement C {
  func f(x: integer, y: float) => void {
    /* while statement requires a semicolon after the block */
    while (1 < 2) { write(123); } ;

    /* if/then/else also ends with a semicolon */
    if (2 == 2) then { write(1); } else { write(0); } ;
  }
}