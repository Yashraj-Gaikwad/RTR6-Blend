	// ***** 1st sphere on 1st column, emerald *****
	// ambient material
	material[0] = 0.0215f; // r
	material[1] = 0.1745f; // g
	material[2] = 0.0215f; // b
	material[3] = 1.0f;   // a
	glMaterialfv(GL_FRONT, GL_, material);

	// diffuse material
	material[0] = 0.07568f; // r
	material[1] = 0.61424f; // g
	material[2] = 0.07568f; // b
	material[3] = 1.0f;    // a
	glMaterialfv(GL_FRONT, GL_, material);

	// specular material
	material[0] = 0.633f;    // r
	material[1] = 0.727811f; // g
	material[2] = 0.633f;    // b
	material[3] = 1.0f;     // a
	glMaterialfv(GL_FRONT, GL_, material);

	// shininess
	material = 0.6 * 128f;
	glMaterialf(material, material, material);

	// geometry
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	glTranslatef(material, material, 0.0f);
	gluSphere(quadric, 1.0f, 30, 30);
	// *******************************************************

	// ***** 2nd sphere on 1st column, jade *****
	// ambient material
	material[0] = 0.135f;  // r
	material[1] = 0.2225f; // g
	material[2] = 0.1575f; // b
	material[3] = 1.0f;   // a
	glMaterialfv(GL_FRONT, GL_, material);

	// diffuse material
	material[0] = 0.54f; // r
	material[1] = 0.89f; // g
	material[2] = 0.63f; // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// specular material
	material[0] = 0.316228f; // r
	material[1] = 0.316228f; // g
	material[2] = 0.316228f; // b
	material[3] = 1.0f;     // a
	glMaterialfv(GL_FRONT, GL_, material);

	// shininess
	material = 0.1 * 128f;
	glMaterialf(material, material, material);

	// geometry
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	glTranslatef(material, material, 0.0f);
	gluSphere(quadric, 1.0f, 30, 30);
	// *******************************************************

	// ***** 3rd sphere on 1st column, obsidian *****
	// ambient material
	material[0] = 0.05375f; // r
	material[1] = 0.05f;    // g
	material[2] = 0.06625f; // b
	material[3] = 1.0f;    // a
	glMaterialfv(GL_FRONT, GL_, material);

	// diffuse material
	material[0] = 0.18275f; // r
	material[1] = 0.17f;    // g
	material[2] = 0.22525f; // b
	material[3] = 1.0f;    // a
	glMaterialfv(GL_FRONT, GL_, material);

	// specular material
	material[0] = 0.332741f; // r
	material[1] = 0.328634f; // g
	material[2] = 0.346435f; // b
	material[3] = 1.0f;     // a
	glMaterialfv(GL_FRONT, GL_, material);

	// shininess
	material = 0.3 * 128f;
	glMaterialf(material, material, material);

	// geometry
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	glTranslatef(material, material, 0.0f);
	gluSphere(quadric, 1.0f, 30, 30);
	// *******************************************************

	// ***** 4th sphere on 1st column, pearl *****
	// ambient material
	material[0] = 0.25f;    // r
	material[1] = 0.20725f; // g
	material[2] = 0.20725f; // b
	material[3] = 1.0f;    // a
	glMaterialfv(GL_FRONT, GL_, material);

	// diffuse material
	material[0] = 1.0f;   // r
	material[1] = 0.829f; // g
	material[2] = 0.829f; // b
	material[3] = 1.0f;  // a
	glMaterialfv(GL_FRONT, GL_, material);

	// specular material
	material[0] = 0.296648f; // r
	material[1] = 0.296648f; // g
	material[2] = 0.296648f; // b
	material[3] = 1.0f;     // a
	glMaterialfv(GL_FRONT, GL_, material);

	// shininess
	material = 0.088 * 128f;
	glMaterialf(material, material, material);

	// geometry
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	glTranslatef(material, material, 0.0f);
	gluSphere(quadric, 1.0f, 30, 30);
	// *******************************************************

	// ***** 5th sphere on 1st column, ruby *****
	// ambient material
	material[0] = 0.1745f;  // r
	material[1] = 0.01175f; // g
	material[2] = 0.01175f; // b
	material[3] = 1.0f;    // a
	glMaterialfv(GL_FRONT, GL_, material);

	// diffuse material
	material[0] = 0.61424f; // r
	material[1] = 0.04136f; // g
	material[2] = 0.04136f; // b
	material[3] = 1.0f;    // a
	glMaterialfv(GL_FRONT, GL_, material);

	// specular material
	material[0] = 0.727811f; // r
	material[1] = 0.626959f; // g
	material[2] = 0.626959f; // b
	material[3] = 1.0f;     // a
	glMaterialfv(GL_FRONT, GL_, material);

	// shininess
	material = 0.6 * 128f;
	glMaterialf(material, material, material);

	// geometry
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	glTranslatef(material, material, 0.0f);
	gluSphere(quadric, 1.0f, 30, 30);
	// *******************************************************

	// ***** 6th sphere on 1st column, turquoise *****
	// ambient material
	material[0] = 0.1f;     // r
	material[1] = 0.18725f; // g
	material[2] = 0.1745f;  // b
	material[3] = 1.0f;    // a
	glMaterialfv(GL_FRONT, GL_, material);

	// diffuse material
	material[0] = 0.396f;   // r
	material[1] = 0.74151f; // g
	material[2] = 0.69102f; // b
	material[3] = 1.0f;    // a
	glMaterialfv(GL_FRONT, GL_, material);

	// specular material
	material[0] = 0.297254f; // r
	material[1] = 0.30829f;  // g
	material[2] = 0.306678f; // b
	material[3] = 1.0f;     // a
	glMaterialfv(GL_FRONT, GL_, material);

	// shininess
	material = 0.1 * 128f;
	glMaterialf(material, material, material);

	// geometry
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	glTranslatef(material, material, 0.0f);
	gluSphere(quadric, 1.0f, 30, 30);
	// *******************************************************
	// *******************************************************
	// *******************************************************

	// ***** 1st sphere on 2nd column, brass *****
	// ambient material
	material[0] = 0.329412f; // r
	material[1] = 0.223529f; // g
	material[2] = 0.027451f; // b
	material[3] = 1.0f;     // a
	glMaterialfv(GL_FRONT, GL_, material);

	// diffuse material
	material[0] = 0.780392f; // r
	material[1] = 0.568627f; // g
	material[2] = 0.113725f; // b
	material[3] = 1.0f;     // a
	glMaterialfv(GL_FRONT, GL_, material);

	// specular material
	material[0] = 0.992157f; // r
	material[1] = 0.941176f; // g
	material[2] = 0.807843f; // b
	material[3] = 1.0f;     // a
	glMaterialfv(GL_FRONT, GL_, material);

	// shininess
	material = 0.21794872 * 128f;
	glMaterialf(material, material, material);

	// geometry
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	glTranslatef(material, material, 0.0f);
	gluSphere(quadric, 1.0f, 30, 30);
	// *******************************************************

	// ***** 2nd sphere on 2nd column, bronze *****
	// ambient material
	material[0] = 0.2125f; // r
	material[1] = 0.1275f; // g
	material[2] = 0.054f;  // b
	material[3] = 1.0f;   // a
	glMaterialfv(GL_FRONT, GL_, material);

	// diffuse material
	material[0] = 0.714f;   // r
	material[1] = 0.4284f;  // g
	material[2] = 0.18144f; // b
	material[3] = 1.0f;    // a
	glMaterialfv(GL_FRONT, GL_, material);

	// specular material
	material[0] = 0.393548f; // r
	material[1] = 0.271906f; // g
	material[2] = 0.166721f; // b
	material[3] = 1.0f;     // a
	glMaterialfv(GL_FRONT, GL_, material);

	// shininess
	material = 0.2 * 128f;
	glMaterialf(material, material, material);

	// geometry
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	glTranslatef(material, material, 0.0f);
	gluSphere(quadric, 1.0f, 30, 30);
	// *******************************************************

	// ***** 3rd sphere on 2nd column, chrome *****
	// ambient material
	material[0] = 0.25f; // r
	material[1] = 0.25f; // g
	material[2] = 0.25f; // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// diffuse material
	material[0] = 0.4f;  // r
	material[1] = 0.4f;  // g
	material[2] = 0.4f;  // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// specular material
	material[0] = 0.774597f; // r
	material[1] = 0.774597f; // g
	material[2] = 0.774597f; // b
	material[3] = 1.0f;     // a
	glMaterialfv(GL_FRONT, GL_, material);

	// shininess
	material = 0.6 * 128f;
	glMaterialf(material, material, material);

	// geometry
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	glTranslatef(material, material, 0.0f);
	gluSphere(quadric, 1.0f, 30, 30);
	// *******************************************************

	// ***** 4th sphere on 2nd column, copper *****
	// ambient material
	material[0] = 0.19125f; // r
	material[1] = 0.0735f;  // g
	material[2] = 0.0225f;  // b
	material[3] = 1.0f;    // a
	glMaterialfv(GL_FRONT, GL_, material);

	// diffuse material
	material[0] = 0.7038f;  // r
	material[1] = 0.27048f; // g
	material[2] = 0.0828f;  // b
	material[3] = 1.0f;    // a
	glMaterialfv(GL_FRONT, GL_, material);

	// specular material
	material[0] = 0.256777f; // r
	material[1] = 0.137622f; // g
	material[2] = 0.086014f; // b
	material[3] = 1.0f;     // a
	glMaterialfv(GL_FRONT, GL_, material);

	// shininess
	material = 0.1 * 128f;
	glMaterialf(material, material, material);

	// geometry
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	glTranslatef(material, material, 0.0f);
	gluSphere(quadric, 1.0f, 30, 30);
	// *******************************************************

	// ***** 5th sphere on 2nd column, gold *****
	// ambient material
	material[0] = 0.24725f; // r
	material[1] = 0.1995f;  // g
	material[2] = 0.0745f;  // b
	material[3] = 1.0f;    // a
	glMaterialfv(GL_FRONT, GL_, material);

	// diffuse material
	material[0] = 0.75164f; // r
	material[1] = 0.60648f; // g
	material[2] = 0.22648f; // b
	material[3] = 1.0f;    // a
	glMaterialfv(GL_FRONT, GL_, material);

	// specular material
	material[0] = 0.628281f; // r
	material[1] = 0.555802f; // g
	material[2] = 0.366065f; // b
	material[3] = 1.0f;     // a
	glMaterialfv(GL_FRONT, GL_, material);

	// shininess
	material = 0.4 * 128f;
	glMaterialf(material, material, material);

	// geometry
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	glTranslatef(material, material, 0.0f);
	gluSphere(quadric, 1.0f, 30, 30);
	// *******************************************************

	// ***** 6th sphere on 2nd column, silver *****
	// ambient material
	material[0] = 0.19225f; // r
	material[1] = 0.19225f; // g
	material[2] = 0.19225f; // b
	material[3] = 1.0f;    // a
	glMaterialfv(GL_FRONT, GL_, material);

	// diffuse material
	material[0] = 0.50754f; // r
	material[1] = 0.50754f; // g
	material[2] = 0.50754f; // b
	material[3] = 1.0f;    // a
	glMaterialfv(GL_FRONT, GL_, material);

	// specular material
	material[0] = 0.508273f; // r
	material[1] = 0.508273f; // g
	material[2] = 0.508273f; // b
	material[3] = 1.0f;     // a
	glMaterialfv(GL_FRONT, GL_, material);

	// shininess
	material = 0.4 * 128f;
	glMaterialf(material, material, material);

	// geometry
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	glTranslatef(material, material, 0.0f);
	gluSphere(quadric, 1.0f, 30, 30);
	// *******************************************************
	// *******************************************************
	// *******************************************************

	// ***** 1st sphere on 3rd column, black *****
	// ambient material
	material[0] = 0.0f;  // r
	material[1] = 0.0f;  // g
	material[2] = 0.0f;  // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// diffuse material
	material[0] = 0.01f; // r
	material[1] = 0.01f; // g
	material[2] = 0.01f; // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// specular material
	material[0] = 0.50f; // r
	material[1] = 0.50f; // g
	material[2] = 0.50f; // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// shininess
	material = 0.25 * 128f;
	glMaterialf(material, material, material);

	// geometry
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	glTranslatef(material, material, 0.0f);
	gluSphere(quadric, 1.0f, 30, 30);
	// *******************************************************

	// ***** 2nd sphere on 3rd column, cyan *****
	// ambient material
	material[0] = 0.0f;  // r
	material[1] = 0.1f;  // g
	material[2] = 0.06f; // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// diffuse material
	material[0] = 0.0f;        // r
	material[1] = 0.50980392f; // g
	material[2] = 0.50980392f; // b
	material[3] = 1.0f;       // a
	glMaterialfv(GL_FRONT, GL_, material);

	// specular material
	material[0] = 0.50196078f; // r
	material[1] = 0.50196078f; // g
	material[2] = 0.50196078f; // b
	material[3] = 1.0f;       // a
	glMaterialfv(GL_FRONT, GL_, material);

	// shininess
	material = 0.25 * 128f;
	glMaterialf(material, material, material);

	// geometry
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	glTranslatef(material, material, 0.0f);
	gluSphere(quadric, 1.0f, 30, 30);
	// *******************************************************

	// ***** 3rd sphere on 2nd column, green *****
	// ambient material
	material[0] = 0.0f;  // r
	material[1] = 0.0f;  // g
	material[2] = 0.0f;  // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// diffuse material
	material[0] = 0.1f;  // r
	material[1] = 0.35f; // g
	material[2] = 0.1f;  // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// specular material
	material[0] = 0.45f; // r
	material[1] = 0.55f; // g
	material[2] = 0.45f; // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// shininess
	material = 0.25 * 128f;
	glMaterialf(material, material, material);

	// geometry
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	glTranslatef(material, material, 0.0f);
	gluSphere(quadric, 1.0f, 30, 30);
	// *******************************************************

	// ***** 4th sphere on 3rd column, red *****
	// ambient material
	material[0] = 0.0f;  // r
	material[1] = 0.0f;  // g
	material[2] = 0.0f;  // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// diffuse material
	material[0] = 0.5f;  // r
	material[1] = 0.0f;  // g
	material[2] = 0.0f;  // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// specular material
	material[0] = 0.7f;  // r
	material[1] = 0.6f;  // g
	material[2] = 0.6f;  // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// shininess
	material = 0.25 * 128f;
	glMaterialf(material, material, material);

	// geometry
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	glTranslatef(material, material, 0.0f);
	gluSphere(quadric, 1.0f, 30, 30);
	// *******************************************************

	// ***** 5th sphere on 3rd column, white *****
	// ambient material
	material[0] = 0.0f;  // r
	material[1] = 0.0f;  // g
	material[2] = 0.0f;  // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// diffuse material
	material[0] = 0.55f; // r
	material[1] = 0.55f; // g
	material[2] = 0.55f; // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// specular material
	material[0] = 0.70f; // r
	material[1] = 0.70f; // g
	material[2] = 0.70f; // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// shininess
	material = 0.25 * 128f;
	glMaterialf(material, material, material);

	// geometry
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	glTranslatef(material, material, 0.0f);
	gluSphere(quadric, 1.0f, 30, 30);
	// *******************************************************

	// ***** 6th sphere on 3rd column, yellow plastic *****
	// ambient material
	material[0] = 0.0f;  // r
	material[1] = 0.0f;  // g
	material[2] = 0.0f;  // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// diffuse material
	material[0] = 0.5f;  // r
	material[1] = 0.5f;  // g
	material[2] = 0.0f;  // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// specular material
	material[0] = 0.60f; // r
	material[1] = 0.60f; // g
	material[2] = 0.50f; // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// shininess
	material = 0.25 * 128f;
	glMaterialf(material, material, material);

	// geometry
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	glTranslatef(material, material, 0.0f);
	gluSphere(quadric, 1.0f, 30, 30);
	// *******************************************************
	// *******************************************************
	// *******************************************************

	// ***** 1st sphere on 4th column, black *****
	// ambient material
	material[0] = 0.02f; // r
	material[1] = 0.02f; // g
	material[2] = 0.02f; // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// diffuse material
	material[0] = 0.01f; // r
	material[1] = 0.01f; // g
	material[2] = 0.01f; // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// specular material
	material[0] = 0.4f;  // r
	material[1] = 0.4f;  // g
	material[2] = 0.4f;  // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// shininess
	material = 0.078125 * 128f;
	glMaterialf(material, material, material);

	// geometry
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	glTranslatef(material, material, 0.0f);
	gluSphere(quadric, 1.0f, 30, 30);
	// *******************************************************

	// ***** 2nd sphere on 4th column, cyan *****
	// ambient material
	material[0] = 0.0f;  // r
	material[1] = 0.05f; // g
	material[2] = 0.05f; // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// diffuse material
	material[0] = 0.4f;  // r
	material[1] = 0.5f;  // g
	material[2] = 0.5f;  // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// specular material
	material[0] = 0.04f; // r
	material[1] = 0.7f;  // g
	material[2] = 0.7f;  // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// shininess
	material = 0.078125 * 128f;
	glMaterialf(material, material, material);

	// geometry
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	glTranslatef(material, material, 0.0f);
	gluSphere(quadric, 1.0f, 30, 30);
	// *******************************************************

	// ***** 3rd sphere on 4th column, green *****
	// ambient material
	material[0] = 0.0f;  // r
	material[1] = 0.05f; // g
	material[2] = 0.0f;  // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// diffuse material
	material[0] = 0.4f;  // r
	material[1] = 0.5f;  // g
	material[2] = 0.4f;  // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// specular material
	material[0] = 0.04f; // r
	material[1] = 0.7f;  // g
	material[2] = 0.04f; // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// shininess
	material = 0.078125 * 128f;
	glMaterialf(material, material, material);

	// geometry
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	glTranslatef(material, material, 0.0f);
	gluSphere(quadric, 1.0f, 30, 30);
	// *******************************************************

	// ***** 4th sphere on 4th column, red *****
	// ambient material
	material[0] = 0.05f; // r
	material[1] = 0.0f;  // g
	material[2] = 0.0f;  // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// diffuse material
	material[0] = 0.5f;  // r
	material[1] = 0.4f;  // g
	material[2] = 0.4f;  // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// specular material
	material[0] = 0.7f;  // r
	material[1] = 0.04f; // g
	material[2] = 0.04f; // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// shininess
	material = 0.078125 * 128f;
	glMaterialf(material, material, material);

	// geometry
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	glTranslatef(material, material, 0.0f);
	gluSphere(quadric, 1.0f, 30, 30);
	// *******************************************************

	// ***** 5th sphere on 4th column, white *****
	// ambient material
	material[0] = 0.05f; // r
	material[1] = 0.05f; // g
	material[2] = 0.05f; // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// diffuse material
	material[0] = 0.5f;  // r
	material[1] = 0.5f;  // g
	material[2] = 0.5f;  // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// specular material
	material[0] = 0.7f;  // r
	material[1] = 0.7f;  // g
	material[2] = 0.7f;  // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// shininess
	material = 0.078125 * 128f;
	glMaterialf(material, material, material);

	// geometry
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	glTranslatef(material, material, 0.0f);
	gluSphere(quadric, 1.0f, 30, 30);
	// *******************************************************

	// ***** 6th sphere on 4th column, yellow rubber *****
	// ambient material
	material[0] = 0.05f; // r
	material[1] = 0.05f; // g
	material[2] = 0.0f;  // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// diffuse material
	material[0] = 0.5f;  // r
	material[1] = 0.5f;  // g
	material[2] = 0.4f;  // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// specular material
	material[0] = 0.7f;  // r
	material[1] = 0.7f;  // g
	material[2] = 0.04f; // b
	material[3] = 1.0f; // a
	glMaterialfv(GL_FRONT, GL_, material);

	// shininess
	material = 0.078125 * 128f;
	glMaterialf(material, material, material);

	// geometry
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	glTranslatef(material, material, 0.0f);
	gluSphere(quadric, 1.0f, 30, 30);
	// *******************************************************
	// *******************************************************
	// *******************************************************
