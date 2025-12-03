import logging
import boto3
import json
import ask_sdk_core.utils as ask_utils
from ask_sdk_core.skill_builder import SkillBuilder
from ask_sdk_core.dispatch_components import AbstractRequestHandler, AbstractExceptionHandler
from ask_sdk_core.handler_input import HandlerInput
from ask_sdk_model import Response

logger = logging.getLogger(_name_)
logger.setLevel(logging.INFO)


dynamodb = boto3.resource('dynamodb')
table = dynamodb.Table('user_thing')
client = boto3.client('iot-data')



def get_user_id(handler_input):
    return handler_input.request_envelope.session.user.user_id

def get_thing_name_from_db(user_id):
    response = table.get_item(Key={'user_id': user_id})
    
    if 'Item' in response:
        logger.info(f"Thing name encontrado: {response['Item']['thing_name']}")
        return response['Item']['thing_name']
    else:
        logger.warning(f"No se encontró item para el user_id: {user_id}")
        return None


def get_thing_shadow(thing_name):
    try:
        response = client.get_thing_shadow(thingName=thing_name)
        streaming_body = response['payload']
        json_state = json.loads(streaming_body.read())
        return json_state
    except Exception as e:
        logger.error(f"Error al obtener el shadow: {e}")
        return None

def update_thing_shadow(thing_name, bomba_value):
    payload = {
        "state": {
            "desired": {
                "bomba": bomba_value
            }
        }
    }
    try:
        response = client.update_thing_shadow(
            thingName=thing_name,
            payload=json.dumps(payload)
        )
        return response
    except Exception as e:
        logger.error(f"Error al actualizar el shadow: {e}")
        return None

# Handlers para Alexa

class LaunchRequestHandler(AbstractRequestHandler):
    def can_handle(self, handler_input):
        return ask_utils.is_request_type("LaunchRequest")(handler_input)

    def handle(self, handler_input):
        user_id = get_user_id(handler_input)
        thing_name = get_thing_name_from_db(user_id)
        
        if not thing_name:
            speak_output = "No pude encontrar tu dispositivo. Intenta más tarde."
        else:
            speak_output = f"Bienvenido a tu objeto inteligente asociado a {thing_name}. ¿Qué te gustaría hacer ahora?"

        return handler_input.response_builder.speak(speak_output).ask(speak_output).response


class TurnOnIntentHandler(AbstractRequestHandler):
    def can_handle(self, handler_input):
        return ask_utils.is_intent_name("TurnOnIntent")(handler_input)

    def handle(self, handler_input):
        user_id = get_user_id(handler_input)
        thing_name = get_thing_name_from_db(user_id)
        
        if not thing_name:
            speak_output = "No pude encontrar tu dispositivo. Intenta más tarde."
        else:
            update_thing_shadow(thing_name, "on")
            speak_output = "La bomba ha sido encendida."

        return handler_input.response_builder.speak(speak_output).ask("¿Deseas hacer algo más?").response


class TurnOffIntentHandler(AbstractRequestHandler):
    def can_handle(self, handler_input):
        return ask_utils.is_intent_name("TurnOffIntent")(handler_input)

    def handle(self, handler_input):
        user_id = get_user_id(handler_input)
        thing_name = get_thing_name_from_db(user_id)
        
        if not thing_name:
            speak_output = "No pude encontrar tu dispositivo. Intenta más tarde."
        else:
            update_thing_shadow(thing_name, "off")
            speak_output = "La bomba ha sido apagada."

        return handler_input.response_builder.speak(speak_output).ask("¿Quieres hacer algo más?").response


class StateIntentHandler(AbstractRequestHandler):
    def can_handle(self, handler_input):
        return ask_utils.is_intent_name("StateIntent")(handler_input)

    def handle(self, handler_input):
        user_id = get_user_id(handler_input)
        thing_name = get_thing_name_from_db(user_id)
        
        if not thing_name:
            speak_output = "No pude encontrar tu dispositivo. Intenta más tarde."
        else:
            shadow = get_thing_shadow(thing_name)
            if shadow:
                bomba = shadow['state']['reported'].get('bomba', 'desconocido')
                speak_output = f"La bomba está {bomba}."
            else:
                speak_output = "No pude obtener el estado de la bomba."

        return handler_input.response_builder.speak(speak_output).ask("¿Qué más deseas saber?").response


class HumedadIntentHandler(AbstractRequestHandler):
    def can_handle(self, handler_input):
        return ask_utils.is_intent_name("HumedadIntent")(handler_input)

    def handle(self, handler_input):
        user_id = get_user_id(handler_input)
        thing_name = get_thing_name_from_db(user_id)
        
        if not thing_name:
            speak_output = "No pude encontrar tu dispositivo. Intenta más tarde."
        else:
            shadow = get_thing_shadow(thing_name)
            if shadow:
                humedad = shadow['state']['reported'].get('humedad_actual', 'desconocida')
                speak_output = f"La humedad es de {humedad}."
            else:
                speak_output = "No pude obtener el valor de la humedad."

        return handler_input.response_builder.speak(speak_output).ask("¿Quieres consultar otra cosa?").response


class HelpIntentHandler(AbstractRequestHandler):
    def can_handle(self, handler_input):
        return ask_utils.is_intent_name("AMAZON.HelpIntent")(handler_input)

    def handle(self, handler_input):
        speak_output = "Puedes decir encender la bomba o consultar la humedad. ¿En qué puedo ayudarte?"
        return handler_input.response_builder.speak(speak_output).ask(speak_output).response


class CancelOrStopIntentHandler(AbstractRequestHandler):
    def can_handle(self, handler_input):
        return (
            ask_utils.is_intent_name("AMAZON.CancelIntent")(handler_input)
            or ask_utils.is_intent_name("AMAZON.StopIntent")(handler_input)
        )

    def handle(self, handler_input):
        speak_output = "Adiós!"
        return handler_input.response_builder.speak(speak_output).response


class FallbackIntentHandler(AbstractRequestHandler):
    def can_handle(self, handler_input):
        return ask_utils.is_intent_name("AMAZON.FallbackIntent")(handler_input)

    def handle(self, handler_input):
        speech = "No estoy seguro de eso. Puedes decir encender la bomba o consultar la humedad."
        reprompt = "¿Qué deseas hacer?"
        return handler_input.response_builder.speak(speech).ask(reprompt).response


class SessionEndedRequestHandler(AbstractRequestHandler):
    def can_handle(self, handler_input):
        return ask_utils.is_request_type("SessionEndedRequest")(handler_input)

    def handle(self, handler_input):
        return handler_input.response_builder.response


class CatchAllExceptionHandler(AbstractExceptionHandler):
    def can_handle(self, handler_input, exception):
        return True

    def handle(self, handler_input, exception):
        logger.error(exception, exc_info=True)
        speak_output = "Lo siento, tuve un problema. Intenta nuevamente."
        return handler_input.response_builder.speak(speak_output).ask("¿Puedes repetirlo?").response


sb = SkillBuilder()

sb.add_request_handler(LaunchRequestHandler())
sb.add_request_handler(TurnOnIntentHandler())
sb.add_request_handler(TurnOffIntentHandler())
sb.add_request_handler(StateIntentHandler())
sb.add_request_handler(HumedadIntentHandler())
sb.add_request_handler(HelpIntentHandler())
sb.add_request_handler(CancelOrStopIntentHandler())
sb.add_request_handler(FallbackIntentHandler())
sb.add_request_handler(SessionEndedRequestHandler())

sb.add_exception_handler(CatchAllExceptionHandler())

lambda_handler = sb.lambda_handler()