Feature: Pieces and spawning

  Scenario: A new game starts with an empty board
    Given a new game
    Then the board is 20 rows by 10 columns
    And the board is empty
    And the score is 0

  Scenario: Pieces come from a shuffled bag of 7
    Given a new game with random seed 42
    When 70 pieces are played
    Then every group of 7 pieces contains all 7 shapes
    And the groups are not all in the same order

  Scenario Outline: Pieces start centred in the top two rows
    Given a new game
    When the piece <shape> is released
    Then the piece is at columns <columns> and rows <rows>

    Examples:
      | shape | columns | rows |
      | I     | 3-6     | 0-0  |
      | O     | 4-5     | 0-1  |
      | T     | 3-5     | 0-1  |
      | S     | 3-5     | 0-1  |
      | Z     | 3-5     | 0-1  |
      | J     | 3-5     | 0-1  |
      | L     | 3-5     | 0-1  |

  Scenario: A blocked start position moves left first
    Given a new game
    And the top rows are
      """
      .....#....
      """
    When the piece O is released
    Then the piece is at columns 3-4 and rows 0-1

  Scenario: The scan reaches the far edge of the board
    Given a new game
    And the top rows are
      """
      ########..
      """
    When the piece O is released
    Then the piece is at columns 8-9 and rows 0-1

  Scenario: The scan reaches the left edge for the widest piece
    Given a new game
    And the top rows are
      """
      ....######
      """
    When the piece I is released
    Then the piece is at columns 0-3 and rows 0-0

  Scenario: The game ends when no start position is free
    Given a new game
    And the top rows are
      """
      #.#.#.#.#.
      """
    When the piece O is released
    Then the "game over" screen is shown
    And the sound "gameover" was played
