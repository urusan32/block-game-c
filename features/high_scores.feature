Feature: Game over and high scores

  Scenario: Entering initials for a top 10 score
    Given scores.txt contains
      """
      BOB 9000 5
      SUE 1000 2
      """
    And a new game
    And the score is 4000
    When the stack reaches the top
    Then the "game over" screen is shown
    And the player is asked for initials
    When the player presses A, B, Backspace, C, Enter
    Then the "game over" screen is shown
    And the initials are "AC"
    When the player presses E, F, Enter
    Then the "high scores" screen is shown
    And entry 2 is highlighted
    And scores.txt holds
      """
      BOB 9000 5
      ACE 4000 0
      SUE 1000 2
      """
    When the player presses Enter
    Then the "menu" screen is shown
    When the player presses Down, Enter
    Then no entry is highlighted

  Scenario: Scores survive a restart
    Given a new game
    And the score is 777
    When the stack reaches the top
    And the player presses N, E, W, Enter
    And the game is closed and launched again
    Then the high scores are
      """
      NEW 777 0
      """

  Scenario Outline: A score outside the top 10
    Given a full high score list where the lowest score is 500
    And a new game
    And the score is <score>
    When the stack reaches the top
    Then the "game over" screen is shown
    And the player is not asked for initials
    When the player presses <key>
    Then the "menu" screen is shown

    Examples:
      | score | key   |
      | 499   | Enter |
      | 500   | Esc   |

  Scenario: A new score pushes out the lowest
    Given a full high score list where the lowest score is 500
    And a new game
    And the score is 501
    When the stack reaches the top
    And the player presses X, Y, Z, Enter
    Then entry 10 is highlighted
    And the high scores are
      """
      AAA 1400 1
      AAA 1300 1
      AAA 1200 1
      AAA 1100 1
      AAA 1000 1
      AAA 900 1
      AAA 800 1
      AAA 700 1
      AAA 600 1
      XYZ 501 0
      """

  Scenario: A missing file is an empty list
    Given the game has been launched
    Then there are no high scores

  Scenario: An unreadable file is an empty list
    Given scores.txt is a directory
    And the game has been launched
    Then there are no high scores

  Scenario: Bad lines are skipped and the rest sorted
    Given scores.txt contains
      """
      LOW 100 1
      nonsense
      ABCD 300 1
      AB 300 1
      NEG -5 1
      XXX 12x 1
      XXX 100
      XXX 99999999999999999999999 1
      XXX 100 1 extra

      TOP 900 8
      """
    And the game has been launched
    Then the high scores are
      """
      TOP 900 8
      LOW 100 1
      """

  Scenario: Only the top 10 of a long file are kept
    Given scores.txt contains
      """
      AAA 1 0
      AAA 2 0
      AAA 3 0
      AAA 4 0
      AAA 5 0
      AAA 6 0
      AAA 7 0
      AAA 8 0
      AAA 9 0
      AAA 10 0
      AAA 11 0
      """
    And the game has been launched
    Then the high scores are
      """
      AAA 11 0
      AAA 10 0
      AAA 9 0
      AAA 8 0
      AAA 7 0
      AAA 6 0
      AAA 5 0
      AAA 4 0
      AAA 3 0
      AAA 2 0
      """
