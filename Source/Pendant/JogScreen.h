const int WHEEL_UPDATE_TIME = 100; // don't send wheel updates more than once every 100ms
const int JOYSTICK_UPDATE_MIN_TIME = 10; // don't send joystick updates more than once every 10ms
const int JOYSTICK_UPDATE_MAX_TIME = 200; // send joystick updates at least once every 200ms

const char g_AxisName[9] = {' ', 'X', 'Y', ' ', 'Z', ' ', ' ', ' ', 'A'};

#if USE_SHARED_STATE
JogScreen::ActiveState *JogScreen::GetActiveState( void )
{
	Assert(IsActive());
	return &g_ScreenTimeshare.jog;
}
#endif

void JogScreen::SetAxis( uint8_t axis )
{
	auto *pState = GetActiveState();
	uint8_t old = pState->m_Axis;
	pState->m_Axis = axis;
	if (old == 3 && axis != 3)
	{
		Serial.print(g_StrJOG2);
		Serial.println(ROMSTR("JXY0,0"));
	}
	else if (old != 3 && axis == 3)
	{
		GetJoystick(&pState->m_OldJoyX, &pState->m_OldJoyY);
	}
	if (old == 4 && axis != 4)
	{
		CancelJogUp();
	}
}

JogScreen::JogScreen( void )
{
	m_StepRateCount = 2;
	m_StepRates[0] = 10;
	m_StepRates[1] = 100;

	m_AngleRateCount = 2;
	m_AngleRates[0] = 10;
	m_AngleRates[1] = 100;
}

void JogScreen::Draw( void )
{
	auto *pState = GetActiveState();

#if PARTIAL_SCREEN_UPDATE
	DrawState *pDrawState = reinterpret_cast<DrawState*>(s_DrawState.custom);
	const bool bDrawAll = s_DrawState.bDrawAll || pDrawState->bWorkSpace != g_bWorkSpace ||
		pDrawState->bShowInches != g_bShowInches || pDrawState->axis != pState->m_Axis ||
		pDrawState->bShowStop != pState->m_bShowStop || pDrawState->bShowActions != pState->m_bShowActions ||
		pDrawState->bShowZUp != pState->m_bShowZUp || pDrawState->bShowAlign != pState->m_bShowAlign ||
#if JOG_4AXIS_VARIANT == 2
		pDrawState->bBack4axis != pState->m_bBack4axis ||
#endif
		pDrawState->stepIndex != m_StepIndex;
	pDrawState->bWorkSpace = g_bWorkSpace;
	pDrawState->bShowInches = g_bShowInches;
	pDrawState->axis = pState->m_Axis;
	pDrawState->bShowStop = pState->m_bShowStop;
	pDrawState->bShowActions = pState->m_bShowActions;
	pDrawState->bShowZUp = pState->m_bShowZUp;
	pDrawState->bShowAlign = pState->m_bShowAlign;
#if JOG_4AXIS_VARIANT == 2
	pDrawState->bBack4axis = pState->m_bBack4axis;
#endif
	pDrawState->stepIndex = m_StepIndex;
	if (bDrawAll && !s_DrawState.bDrawAll)
	{
		ClearBuffer();
	}

	const bool bDrawX = bDrawAll || pDrawState->wx != g_WorkX || pDrawState->ox != g_OffsetX;
	const bool bDrawY = bDrawAll || pDrawState->wy != g_WorkY || pDrawState->oy != g_OffsetY;
	const bool bDrawZ = bDrawAll || pDrawState->wz != g_WorkZ || pDrawState->oz != g_OffsetZ;
	const bool bDrawA = g_bShow4Axis && (bDrawAll || pDrawState->wa != g_WorkA || pDrawState->oa != g_OffsetA);
	pDrawState->wx = g_WorkX;
	pDrawState->ox = g_OffsetX;
	pDrawState->wy = g_WorkY;
	pDrawState->oy = g_OffsetY;
	pDrawState->wz = g_WorkZ;
	pDrawState->oz = g_OffsetZ;
	pDrawState->wa = g_WorkA;
	pDrawState->oa = g_OffsetA;
#else
	const bool bDrawX = true, bDrawY = true, bDrawZ = true, bDrawA = g_bShow4Axis, bDrawAll = true;
#endif
	const int BUTTON_STEP = g_bShow4Axis ? BUTTON_STEP4 : BUTTON_STEP3;
#if JOG_4AXIS_VARIANT == 2
	const int BUTTON_BACK = g_bShow4Axis ? BUTTON_BACK4 : BUTTON_BACK3;
#endif

	if (bDrawAll)
	{
		DrawMachineStatus(g_StrJOG, 3);
#if JOG_4AXIS_VARIANT == 1
		if (!g_bShow4Axis)
#elif JOG_4AXIS_VARIANT == 2
		if (!g_bShow4Axis || !pState->m_bBack4axis)
#endif
		{
			DrawText(13, 1, g_bWorkSpace ? g_StrWCS : g_StrMCS);
		}

		if ((pState->m_Axis & (pState->m_Axis-1)) == 0) // only one axis is selected
		{
			if (pState->m_bShowAlign)
			{
				DrawButton(BUTTON_STEP, ROMSTR("Align"), 5, true);
			}
			else if (g_bShow4Axis)
			{
				int8_t len;
				if (pState->m_Axis == 8)
				{
					uint16_t step = m_AngleRates[m_AngleIndex];
					len = Sprintf(g_TextBuf, STRING_PLUSMINUS "%d.%02d", step/100, step%100);
				}
				else
				{
					uint16_t step = m_StepRates[m_StepIndex];
					len = g_bShowInches ? Sprintf(g_TextBuf, STRING_PLUSMINUS "%d.%03d", step/1000, step%1000) : Sprintf(g_TextBuf, STRING_PLUSMINUS "%d.%02d", step/100, step%100);
				}
				DrawButton(BUTTON_STEP, g_TextBuf, len, false);
			}
			else
			{
				uint16_t step = m_StepRates[m_StepIndex];
				int8_t len = g_bShowInches ? Sprintf(g_TextBuf, "Step %1d.%03d", step/1000, step%1000) : Sprintf(g_TextBuf, "Step %2d.%02d", step/100, step%100);
				DrawButton(BUTTON_STEP, g_TextBuf, len, false);
			}

			if (pState->m_bShowActions)
			{
				DrawButton(BUTTON_GOTO0, ROMSTR("To 0"), 4, true);
				if (g_bWorkSpace)
				{
					DrawButton(BUTTON_SET0, ROMSTR("Set 0"), 5, true);
				}
				else
				{
					DrawUnusedButtons(0x40);
				}
			}
			else if (pState->m_bShowStop)
			{
				DrawButton(BUTTON_STOP, g_StrSTOP, 4, false);
				DrawUnusedButtons(0x40);
			}
			else
			{
				DrawUnusedButtons(0x60);
			}
		}
		else
		{
			// XY selected
			DrawUnusedButtons(0x68);
		}

#if JOG_4AXIS_VARIANT == 1
		DrawButton(BUTTON_BACK, g_StrBack, 4, false);
#elif JOG_4AXIS_VARIANT == 2
		if (!g_bShow4Axis || pState->m_bBack4axis)
		{
			DrawButton(BUTTON_BACK, g_StrBack, 4, g_bShow4Axis);
		}
#endif
	}

	if (bDrawX)
	{
		int8_t len = PrintX(g_TextBuf);
		if (pState->m_Axis & 1)
		{
			SetDrawColor(1);
			DrawBox(0, g_Rows[1] - 1, 8, 10);
			SetDrawColor(0);
			DrawText(0, 1, g_StrBoldX);
			SetDrawColor(1);
			DrawTextBold(len > 8 ? 1 : 2, 1, g_TextBuf);
		}
		else
		{
			SetDrawColor(1);
			DrawText(0, 1, g_StrX);
			DrawText(len > 8 ? 1 : 2, 1, g_TextBuf);
		}
	}

	if (bDrawY)
	{
		int8_t len = PrintY(g_TextBuf);
		if (pState->m_Axis & 2)
		{
			SetDrawColor(1);
			DrawBox(0, g_Rows[2] - 1, 8, 10);
			SetDrawColor(0);
			DrawText(0, 2, g_StrBoldY);
			SetDrawColor(1);
			DrawTextBold(len > 8 ? 1 : 2, 2, g_TextBuf);
		}
		else
		{
			SetDrawColor(1);
			DrawText(0, 2, g_StrY);
			DrawText(len > 8 ? 1 : 2, 2, g_TextBuf);
		}
	}

	if (bDrawZ)
	{
		if (pState->m_bShowZUp)
		{
			DrawButton(BUTTON_Z, ROMSTR("Z Up"), 4, true);
		}
		else
		{
			int8_t len = PrintZ(g_TextBuf);
			if (pState->m_Axis & 4)
			{
				SetDrawColor(1);
				DrawBox(0, g_Rows[3] - 1, 8, 10);
				SetDrawColor(0);
				DrawText(0, 3, g_StrBoldZ);
				SetDrawColor(1);
				DrawTextBold(len > 8 ? 1 : 2, 3, g_TextBuf);
			}
			else
			{
				SetDrawColor(1);
				DrawText(0, 3, g_StrZ);
				DrawText(len > 8 ? 1 : 2, 3, g_TextBuf);
			}
		}
	}

	if (bDrawA)
	{
		int8_t len = PrintA(g_TextBuf);
		if (pState->m_Axis & 8)
		{
			SetDrawColor(1);
			DrawBox(0, g_Rows[4] - 1, 8, 10);
			SetDrawColor(0);
			DrawText(0, 4, g_StrBoldA);
			SetDrawColor(1);
			DrawTextBold(len > 8 ? 1 : 2, 4, g_TextBuf);
		}
		else
		{
			SetDrawColor(1);
			DrawText(0, 4, g_StrA);
			DrawText(len > 8 ? 1 : 2, 4, g_TextBuf);
		}
	}

}

void JogScreen::Update( unsigned long time )
{
	auto *pState = GetActiveState();
	if (g_MachineStatus < STATUS_IDLE && g_MachineStatus != STATUS_JOG && g_MachineStatus != STATUS_RUN)
	{
		CloseScreen();
		return;
	}

	const int BUTTON_STEP = g_bShow4Axis ? BUTTON_STEP4 : BUTTON_STEP3;

	// must be before setting m_LastInputTime, otherwise the STOP button will dismiss itself
	pState->m_bShowStop = g_bCanShowStop && (time - pState->m_LastInputTime > SHOW_STOP_TIME); // half second of no idle and no input
	if (pState->m_bShowActions)
	{
		if (g_MachineStatus != STATUS_IDLE)
		{
			pState->m_bShowActions = false; // hide actions as soon as not idle
		}
	}
	else
	{
		if (time - g_LastBusyTime > 250)
		{
			pState->m_bShowActions = true; // delay showing the actions by 250ms to reduce flicker
		}
	}

	if (g_ButtonState != 0)
	{
		pState->m_LastInputTime = time;
	}

	if (time - pState->m_LastInputTime > JOG_INACTIVITY_TIMER)
	{
		CloseScreen();
		return;
	}

	int8_t button = GetCurrentButton();
	if (button == BUTTON_X)
	{
		SetAxis(TestBit(g_ButtonState, BUTTON_Y) ? 3 : 1);
	}
	else if (button == BUTTON_Y)
	{
		SetAxis(TestBit(g_ButtonState, BUTTON_X) ? 3 : 2);
	}
	else if (button == BUTTON_Z)
	{
		SetAxis(4);
	}
	else if (g_bShow4Axis && button == BUTTON_A)
	{
		SetAxis(8);
	}
	else if (button == BUTTON_JOYSTICK)
	{
		SetAxis(3);
	}

#if JOG_4AXIS_VARIANT == 1
	else if (!g_bShow4Axis && button == BUTTON_WCS)
	{
		g_bWorkSpace = !g_bWorkSpace;
	}
	else if (button == BUTTON_BACK)
	{
		CloseScreen();
		return;
	}
#elif JOG_4AXIS_VARIANT == 2
	if (g_bShow4Axis)
	{
		// 4-axis mode - WCS and Back share a button
		if (button == BUTTON_BACK4)
		{
			pState->m_BackHoldTime = time;
		}

		bool bShow4Axis = pState->m_BackHoldTime != 0 && time - pState->m_BackHoldTime > BUTTON_HOLD_TIME / 2;
		if (bShow4Axis && !pState->m_bBack4axis)
		{
			g_ButtonChangeTimers[BUTTON_BACK4] = 0;
		}
		pState->m_bBack4axis = bShow4Axis;

		if (bShow4Axis && TestBit(g_ButtonHold, BUTTON_BACK4))
		{
			// Back button held down for full time, back out
			CloseScreen();
			return;
		}
		else if (!bShow4Axis && TestBit(g_ButtonUnclick, BUTTON_BACK4))
		{
			// Short tap toggles wcs
			g_bWorkSpace = !g_bWorkSpace;
		}
	}
	else
	{
		// 3-axis mode - WCS and Back work as normal
		if (button == BUTTON_WCS)
		{
			g_bWorkSpace = !g_bWorkSpace;
		}
		else if (button == BUTTON_BACK3)
		{
			CloseScreen();
			return;
		}
	}
#endif


	if (button == BUTTON_Z)
	{
		pState->m_ZHoldTime = time;
	}
	if (button == BUTTON_STEP)
	{
		pState->m_StepHoldTime = time;
	}

	if (pState->m_Axis == 4)
	{
		bool bShowZUp = pState->m_ZHoldTime != 0 && time - pState->m_ZHoldTime > BUTTON_HOLD_TIME / 2;
		if (bShowZUp && !pState->m_bShowZUp)
		{
			g_ButtonChangeTimers[BUTTON_Z] = 0;
		}
		pState->m_bShowZUp = bShowZUp;
		if (bShowZUp)
		{
			g_ButtonDown |= 1 << BUTTON_Z; // hack - set the down state to draw the "hold" highlight persistently
			if (TestBit(g_ButtonHold, BUTTON_Z))
			{
				Serial.print(g_StrPROBE2);
				Serial.println(g_StrZPlus);
				pState->m_bJoggingUp = true;
			}
		}
	}

	if ((pState->m_Axis & (pState->m_Axis-1)) == 0) // only one axis is selected
	{
		bool bShowAlign = pState->m_StepHoldTime != 0 && time - pState->m_StepHoldTime > BUTTON_HOLD_TIME / 2;
		if (bShowAlign && !pState->m_bShowAlign)
		{
			g_ButtonChangeTimers[BUTTON_STEP] = 0;
		}
		pState->m_bShowAlign = bShowAlign;

		if (bShowAlign && TestBit(g_ButtonHold, BUTTON_STEP))
		{
			// Step button held down for full time, align to the step rate
			Serial.print(g_StrJOG2);
			if (pState->m_Axis == 8)
			{
				uint16_t step = m_AngleRates[m_AngleIndex];
				Sprintf(g_TextBuf, "AA%c%c%d.%02d", g_bWorkSpace ? 'L' : 'G', g_AxisName[pState->m_Axis], step/100, step%100);
			}
			else if (g_bShowInches)
			{
				uint16_t step = m_StepRates[m_StepIndex];
				Sprintf(g_TextBuf, "AI%c%c%d.%03d", g_bWorkSpace ? 'L' : 'G', g_AxisName[pState->m_Axis], step/1000, step%1000);
			}
			else
			{
				uint16_t step = m_StepRates[m_StepIndex];
				Sprintf(g_TextBuf, "AM%c%c%d.%02d", g_bWorkSpace ? 'L' : 'G', g_AxisName[pState->m_Axis], step/100, step%100);
			}
			Serial.println(g_TextBuf);
		}
		else if (!bShowAlign && TestBit(g_ButtonUnclick, BUTTON_STEP))
		{
			if (pState->m_Axis == 8)
			{
				m_AngleIndex = (m_AngleIndex + 1) % m_AngleRateCount;
			}
			else
			{
				m_StepIndex = (m_StepIndex + 1) % m_StepRateCount;
			}
		}

		if (pState->m_bShowActions && g_MachineStatus == STATUS_IDLE)
		{
			if (TestBit(g_ButtonHold, BUTTON_SET0) && g_bWorkSpace)
			{
				Sprintf(g_TextBuf, "SET0:%c", g_AxisName[pState->m_Axis]);
				Serial.println(g_TextBuf);
			}
			else if (TestBit(g_ButtonHold, BUTTON_GOTO0))
			{
				Serial.print(g_StrJOG2);
				Sprintf(g_TextBuf, "0%c%c", g_bWorkSpace ? 'L' : 'G', g_AxisName[pState->m_Axis]);
				Serial.println(g_TextBuf);
			}
		}
		else if (pState->m_bShowStop && button == BUTTON_STOP)
		{
			Serial.println(g_StrSTOP);
		}

		// process wheel, but not too frequently
		if (time - pState->m_LastWheelTime >= WHEEL_UPDATE_TIME)
		{
			int16_t wheel = EncoderDrainValue();
			if (wheel != 0)
			{
				pState->m_LastInputTime = time;
				pState->m_LastWheelTime = time;
				if (g_MachineStatus == STATUS_IDLE || g_MachineStatus == STATUS_JOG)
				{
					if (pState->m_Axis == 8)
					{
						uint16_t step = m_AngleRates[m_AngleIndex];
						Sprintf(g_TextBuf, "WA%c%c%d*%d.%02d", g_bWorkSpace ? 'L' : 'G', g_AxisName[pState->m_Axis], wheel, step/100, step%100);
					}
					else if (g_bShowInches)
					{
						uint16_t step = m_StepRates[m_StepIndex];
						Sprintf(g_TextBuf, "WI%c%c%d*%d.%03d", g_bWorkSpace ? 'L' : 'G', g_AxisName[pState->m_Axis], wheel, step/1000, step%1000);
					}
					else
					{
						uint16_t step = m_StepRates[m_StepIndex];
						Sprintf(g_TextBuf, "WM%c%c%d*%d.%02d", g_bWorkSpace ? 'L' : 'G', g_AxisName[pState->m_Axis], wheel, step/100, step%100);
					}
					Serial.print(g_StrJOG2);
					Serial.println(g_TextBuf);
				}
			}
		}
	}
	else if (pState->m_Axis == 3)
	{
		// XY jogging
		int16_t x = 0, y = 0;
		if (!g_CalibrationScreen.ShouldSendXY())
		{
			GetJoystick(&x, &y);
		}
		if (x != 0 || y != 0)
		{
			pState->m_LastInputTime = time;
		}
		if (pState->m_OldJoyX != x || pState->m_OldJoyY != y ||
			((x != 0 || y != 0) && time - pState->m_LastJoystickTime >= JOYSTICK_UPDATE_MAX_TIME))
		{
			int32_t d1 = pState->m_OldJoyX * pState->m_OldJoyX + pState->m_OldJoyY * pState->m_OldJoyY;
			int32_t d2 = x * x + y * y;
			if ((x == 0 && y == 0) || d2 > d1 || time - pState->m_LastJoystickTime >= JOYSTICK_UPDATE_MIN_TIME)
			{
				pState->m_OldJoyX = x;
				pState->m_OldJoyY = y;
				pState->m_LastJoystickTime = time;
				Serial.print(g_StrJOG2);
				Sprintf(g_TextBuf, "JXY%d,%d", x, y);
				Serial.println(g_TextBuf);
			}
		}
	}

	if (!TestBit(g_ButtonState, BUTTON_Z))
	{
		pState->m_ZHoldTime = 0;
		pState->m_bShowZUp = false;
		if (pState->m_bJoggingUp)
		{
			CancelJogUp();
		}
	}
	if (!TestBit(g_ButtonState, BUTTON_STEP))
	{
		pState->m_StepHoldTime = 0;
		pState->m_bShowAlign = false;
	}
#if JOG_4AXIS_VARIANT == 2
	if (g_bShow4Axis && !TestBit(g_ButtonState, BUTTON_BACK4))
	{
		pState->m_BackHoldTime = 0;
		pState->m_bBack4axis = false;
	}
#endif
}

void JogScreen::Activate( unsigned long time )
{
	BaseScreen::Activate(time);
	auto *pState = GetActiveState();
	pState->m_LastInputTime = time;
	pState->m_ZHoldTime = TestBit(g_ButtonState, BUTTON_Z) ? time : 0;
	pState->m_StepHoldTime = 0;
	pState->m_LastWheelTime = time;
	pState->m_LastJoystickTime = time;
	pState->m_bShowStop = false;
	pState->m_bShowActions = true;
	pState->m_bShowZUp = false;
	pState->m_bShowAlign = false;
	pState->m_bJoggingUp = false;
	pState->m_OldJoyX = pState->m_OldJoyY = 0;
	EncoderDrainValue();
}

void JogScreen::Deactivate( void )
{
	SetAxis(0);
}

// Parses the jog step rate string from the PC - |<rate1>|<rate2> ... - up to 5
void JogScreen::ParseJogSteps( const char *str )
{
	m_StepRateCount = 0;
	while (str && m_StepRateCount < 5)
	{
		m_StepRates[m_StepRateCount++] = atol(str + 1);
		str = strchr(str + 1, '|');
	}
	if (m_StepRateCount == 0)
	{
		m_StepRates[0] = 10;
		m_StepRates[1] = 100;
		m_StepRateCount = 2;
	}

	if (m_StepIndex > m_StepRateCount - 1)
	{
		m_StepIndex = m_StepRateCount - 1;
	}
#if PARTIAL_SCREEN_UPDATE
	s_DrawState.bDrawAll = true;
#endif
}

// Parses the angle step rate string from the PC - |<rate1>|<rate2> ... - up to 5
void JogScreen::ParseAngleSteps( const char *str )
{
	m_AngleRateCount = 0;
	while (str && m_AngleRateCount < 5)
	{
		m_AngleRates[m_AngleRateCount++] = atol(str + 1);
		str = strchr(str + 1, '|');
	}
	if (m_AngleRateCount == 0)
	{
		m_AngleRates[0] = 10;
		m_AngleRates[1] = 100;
		m_AngleRateCount = 2;
	}

	if (m_AngleIndex > m_AngleRateCount - 1)
	{
		m_AngleIndex = m_AngleRateCount - 1;
	}
#if PARTIAL_SCREEN_UPDATE
	s_DrawState.bDrawAll = true;
#endif
}

void JogScreen::GetJoystick( int16_t *px, int16_t *py )
{
	*px = QuantizeJoystick((g_RomSettings.calibration[0]&2) ? g_JoyY : g_JoyX, g_RomSettings.calibration);
	*py = QuantizeJoystick((g_RomSettings.calibration[5]&2) ? g_JoyX : g_JoyY, g_RomSettings.calibration + 5);
}

void JogScreen::CancelJogUp( void )
{
	auto *pState = GetActiveState();

	if (pState->m_bJoggingUp)
	{
		Serial.print(g_StrPROBE2);
		Serial.println(g_StrZStop);
		pState->m_bJoggingUp = false;
	}
}
