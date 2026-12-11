Feature: Rotation

  Scenario: Clockwise
    Given a new game
    And the falling piece is T
    When the player presses X
    Then the piece looks like
      """
      #.
      ##
      #.
      """

  Scenario: Up also rotates clockwise
    Given a new game
    And the falling piece is T
    When the player presses Up
    Then the piece looks like
      """
      #.
      ##
      #.
      """

  Scenario: Counter-clockwise
    Given a new game
    And the falling piece is T
    When the player presses Z
    Then the piece looks like
      """
      .#
      ##
      .#
      """

  Scenario: The I piece must fall one row before standing up
    Given a new game
    And the falling piece is I
    When the player presses X
    Then the piece is at columns 3-6 and rows 0-0
    When 800 ms pass
    And the player presses X
    Then the piece is at columns 5-5 and rows 0-3

  Scenario: A piece against the right wall is shifted left to fit
    Given a new game
    And the falling piece is I
    When 800 ms pass
    And the player presses X
    And the player taps Right 9 times
    And the player presses X
    Then the piece is at columns 6-9 and rows 2-2

  Scenario: A piece against the left wall is shifted right to fit
    Given a new game
    And the falling piece is I
    When 800 ms pass
    And the player presses X
    And the player taps Left 9 times
    And the player presses X
    Then the piece is at columns 0-3 and rows 2-2

  Scenario: A shift to the left is tried before one to the right
    Given a new game
    And the top rows are
      """
      ..........
      ..........
      ....#.....
      """
    And the falling piece is T
    When the player presses X
    Then the piece is at columns 3-4 and rows 0-2

  Scenario: Nothing happens when no shift fits
    Given a new game
    And the top rows are
      """
      ..........
      ..........
      ##########
      """
    And the falling piece is T
    When the player presses X
    Then the piece is at columns 3-5 and rows 0-1
    And the sound "rotate" was not played
