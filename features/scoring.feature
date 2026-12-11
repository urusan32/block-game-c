Feature: Scoring, levels and speed

  # The I piece falls the last 16 rows of the well by hard drop: 15 rows x 2 = 30 points.
  Scenario Outline: Points for clearing lines
    Given a game at level <level>
    And the bottom <n> rows are full except the last column
    And an upright I piece is above the last column
    When the player presses Space
    Then the score is <score>

    Examples:
      | level | n | score |
      | 0     | 1 | 130   |
      | 0     | 2 | 330   |
      | 0     | 3 | 530   |
      | 0     | 4 | 830   |
      | 4     | 1 | 530   |
      | 4     | 4 | 4030  |

  Scenario: The clear that reaches a new level scores at the old one
    Given a new game
    And 9 lines have been cleared
    And the bottom 1 rows are full except the last column
    And an upright I piece is above the last column
    When the player presses Space
    Then the score is 130
    And the level is 1
    And the sound "levelup" was played

  Scenario: Soft drop scores 1 point per row
    Given a new game
    And the falling piece is O
    When the player holds Down
    And 500 ms pass
    Then the score is 10

  Scenario: Ordinary falling scores nothing
    Given a new game
    When 8000 ms pass
    Then the score is 0

  Scenario: Hard drop scores 2 points per row
    Given a new game
    And the falling piece is O
    When the player presses Space
    Then the score is 36

  Scenario: The level counts up from the starting level
    Given the game has been launched
    When the player presses Down, Down, Enter, Down, Down, Down
    And the player taps Right 5 times
    And the player presses Esc, Up, Up, Enter
    Then the level is 5
    Given 19 lines have been cleared
    Then the level is 6

  Scenario Outline: Gravity gets faster
    Given a game at level <level>
    Then the gravity interval is <ms> ms

    Examples:
      | level | ms  |
      | 0     | 800 |
      | 1     | 720 |
      | 2     | 630 |
      | 3     | 550 |
      | 4     | 470 |
      | 5     | 380 |
      | 6     | 300 |
      | 7     | 220 |
      | 8     | 130 |
      | 9     | 100 |
      | 10    | 80  |
      | 12    | 80  |
      | 13    | 70  |
      | 15    | 70  |
      | 16    | 50  |
      | 30    | 50  |
