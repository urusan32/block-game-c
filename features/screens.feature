Feature: Menus, pause and options

  Scenario: The main menu
    Given the game has been launched
    Then the "menu" screen is shown
    And the selected menu item is "Start"
    And the menu music plays
    When the player presses Down
    Then the selected menu item is "High Scores"
    When the player presses Down
    Then the selected menu item is "Options"
    When the player presses Down
    Then the selected menu item is "Exit"
    When the player presses Enter
    Then the game exits

  Scenario: Starting a game
    Given the game has been launched
    When the player presses Enter
    Then the "playing" screen is shown
    And the game music plays

  Scenario Outline: Nothing moves while paused
    Given a new game
    And the falling piece is O
    When 500 ms pass
    And the player presses <key>
    Then the "paused" screen is shown
    When 5000 ms pass
    And the player presses Left, Space
    Then the piece is at columns 4-5 and rows 0-1
    When the player presses <key>
    Then the "playing" screen is shown
    When 299 ms pass
    Then the piece is at columns 4-5 and rows 0-1
    When 1 ms pass
    Then the piece is at columns 4-5 and rows 1-2

    Examples:
      | key |
      | Esc |
      | P   |

  Scenario: Down held through a pause soft drops again on resume
    Given a new game
    And the falling piece is O
    When the player holds Down
    And the player presses P
    Then the gravity interval is 800 ms
    When the player presses P
    Then the gravity interval is 50 ms
    When 50 ms pass
    Then the piece is at columns 4-5 and rows 1-2

  Scenario: An arrow held through a pause repeats again after the delay
    Given a new game
    And the falling piece is O
    When the player holds Left
    And the player presses P
    And the player presses P
    Then the piece is at columns 3-4 and rows 0-1
    When 169 ms pass
    Then the piece is at columns 3-4 and rows 0-1
    When 1 ms pass
    Then the piece is at columns 2-3 and rows 0-1

  Scenario: An arrow pressed during a pause repeats on resume
    Given a new game
    And the falling piece is O
    When the player presses P
    And the player holds Right
    And the player presses P
    Then the piece is at columns 4-5 and rows 0-1
    When 170 ms pass
    Then the piece is at columns 5-6 and rows 0-1

  Scenario: An arrow let go during a pause stops repeating
    Given a new game
    And the falling piece is O
    When the player holds Left
    And the player presses P
    And the player lets go of Left
    And the player presses P
    And 500 ms pass
    Then the piece is at columns 3-4 and rows 0-1

  Scenario: The most recently pressed arrow wins on resume
    Given a new game
    And the falling piece is O
    When the player holds Left
    And the player presses P
    And the player holds Right
    And the player presses P
    And 170 ms pass
    Then the piece is at columns 4-5 and rows 0-1

  Scenario: Quitting from the pause screen
    Given a new game
    And the score is 5000
    When the player presses Q
    Then the "playing" screen is shown
    When the player presses P, Q
    Then the "menu" screen is shown
    And there are no high scores

  Scenario: High scores can be opened from the menu
    Given the game has been launched
    When the player presses Down, Enter
    Then the "high scores" screen is shown
    And no entry is highlighted
    When the player presses Esc
    Then the "menu" screen is shown

  Scenario: Music can be turned off
    Given the game has been launched
    When the player presses Down, Down, Enter
    Then the "options" screen is shown
    And the "Music" option is on
    When the player presses Enter
    Then the "Music" option is off
    And no music plays
    When the player presses Esc, Up, Up, Enter
    Then the "playing" screen is shown
    And no music plays

  Scenario: Option values stay in range
    Given the game has been launched
    When the player presses Down, Down, Enter, Down
    And the player taps Right 20 times
    Then the "Music volume" option is 10
    When the player taps Left 20 times
    Then the "Music volume" option is 0
    When the player presses Down, Right
    Then the "Sound effects" option is off
    When the player presses Down
    And the player taps Right 20 times
    Then the "Starting level" option is 9

  Scenario: Options are not saved
    Given the game has been launched
    When the player presses Down, Down, Enter, Enter
    Then the "Music" option is off
    When the game is closed and launched again
    Then the "Music" option is on
