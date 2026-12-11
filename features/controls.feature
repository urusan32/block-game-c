Feature: Controls

  Scenario: Tapping an arrow moves one column
    Given a new game
    And the falling piece is O
    When the player presses Left
    Then the piece is at columns 3-4 and rows 0-1
    When the player presses Right, Right
    Then the piece is at columns 5-6 and rows 0-1
    And the sound "move" was played

  Scenario: Holding an arrow repeats after a delay
    Given a new game
    And the falling piece is O
    When the player holds Left
    Then the piece is at columns 3-4 and rows 0-1
    When 169 ms pass
    Then the piece is at columns 3-4 and rows 0-1
    When 1 ms pass
    Then the piece is at columns 2-3 and rows 0-1
    When 49 ms pass
    Then the piece is at columns 2-3 and rows 0-1
    When 1 ms pass
    Then the piece is at columns 1-2 and rows 0-1
    When the player lets go of Left
    And 300 ms pass
    Then the piece is at columns 1-2 and rows 0-1

  Scenario: The walls stop a piece
    Given a new game
    And the falling piece is O
    When the player taps Left 20 times
    Then the piece is at columns 0-1 and rows 0-1

  Scenario: The stack stops a sideways move
    Given a new game
    And the top rows are
      """
      ...#......
      """
    And the falling piece is O
    When the player presses Left
    Then the piece is at columns 4-5 and rows 0-1
    And the sound "move" was not played
