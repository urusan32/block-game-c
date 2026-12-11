Feature: Falling, locking and clearing

  Scenario: A piece falls one row per gravity tick
    Given a new game
    And the falling piece is O
    When 799 ms pass
    Then the piece is at columns 4-5 and rows 0-1
    When 1 ms pass
    Then the piece is at columns 4-5 and rows 1-2

  Scenario: A resting piece can slide until the next tick locks it
    Given a new game
    And the falling piece is O
    When 14400 ms pass
    Then the piece is at columns 4-5 and rows 18-19
    When 799 ms pass
    And the player presses Left
    Then the board is empty
    When 1 ms pass
    Then the bottom of the board is
      """
      ...##.....
      ...##.....
      """
    And the sound "lock" was played

  Scenario: A resting piece that slides off a ledge keeps falling
    Given a new game
    And the stack is
      """
      ....##....
      ....##....
      """
    And the falling piece is O
    When 12800 ms pass
    Then the piece is at columns 4-5 and rows 16-17
    When the player presses Left, Left
    And 800 ms pass
    Then the piece is at columns 2-3 and rows 17-18

  Scenario: Soft drop falls a row every 50 ms
    Given a new game
    And the falling piece is O
    When the player holds Down
    And 500 ms pass
    Then the piece is at columns 4-5 and rows 10-11
    When the player lets go of Down
    And 799 ms pass
    Then the piece is at columns 4-5 and rows 10-11

  Scenario: Pressing Down late in a tick only drops one row at once
    Given a new game
    And the falling piece is O
    When 790 ms pass
    And the player holds Down
    And 10 ms pass
    Then the piece is at columns 4-5 and rows 1-2

  Scenario: Soft drop locks on a failed tick
    Given a new game
    And the falling piece is O
    When the player holds Down
    And 900 ms pass
    Then the board is empty
    When 50 ms pass
    Then the bottom of the board is
      """
      ....##....
      ....##....
      """

  Scenario: Hard drop locks immediately and the new piece gets a full tick
    Given a new game
    And the falling piece is O
    When 700 ms pass
    And the player presses Space
    Then the bottom of the board is
      """
      ....##....
      ....##....
      """
    When 799 ms pass
    And the player presses Space
    Then the score is 68

  Scenario: Full rows are cleared and the rows above move down
    Given a new game
    And the stack is
      """
      #.........
      ####..####
      .#........
      ####..####
      """
    And the falling piece is O
    When the player presses Space
    Then the score is 136
    And the bottom of the board is
      """
      ..........
      #.........
      ####..####
      .#..##....
      """

  Scenario: Separate full rows are cleared together
    Given a new game
    And the stack is
      """
      #.........
      ###.######
      .#........
      ###.######
      """
    And the falling piece is I
    When 800 ms pass
    And the player presses X, Left, Left, Space
    Then the lines is 2
    And the bottom of the board is
      """
      ..........
      ..........
      #..#......
      .#.#......
      """
    And the sound "clear" was played

  Scenario: Four rows at once
    Given a new game
    And the stack is
      """
      #########.
      #########.
      #########.
      #########.
      """
    And the falling piece is I
    When 800 ms pass
    And the player presses X, Right, Right, Right, Right, Right, Space
    Then the board is empty
    And the lines is 4
    And the sound "clear4" was played
